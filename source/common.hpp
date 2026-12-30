#pragma once 
#include <cmath>
#include <memory>
#include <ostream>
#include <bmath.hpp>

class Material;

struct Ray {
    bmath::Vec3d origin;
    bmath::Vec3d direction;

    inline bmath::Vec3d at(double t) const { 
        return origin + t * direction;
    }
};

struct HitRecord {
    bmath::Vec3d point;                 // impact point
    bmath::Vec3d normal;                // normal on impact point
    double distance;                    // distance between camera and impact
    bool front_face;                    // if true the normal is positive
    std::shared_ptr<Material> material; // material in hit point
    double u, v;                        // texture coords

    void set_face_normal(const Ray& ray, const bmath::Vec3d& outward_normal) {
        front_face = dot(ray.direction, outward_normal) < 0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

inline bmath::Vec3d random_unit_vector() {
    while(true) {
        bmath::Vec3d p = bmath::Vec3d::random(-1,1);
        auto lensq = p.length_squared();
        if (1e-160 < lensq && lensq <= 1) // this value to fix floating-point leak
            return p / sqrt(lensq);
    }
}

inline bmath::Vec3d random_on_hemisphere(const bmath::Vec3d& normal) {
    bmath::Vec3d on_unit_sphere = random_unit_vector();
    if (bmath::dot(on_unit_sphere, normal) > 0.0) // In the same hemisphere as the normal
        return on_unit_sphere;
    else
        return -on_unit_sphere;
}

template<typename T, std::size_t N>
inline bmath::Vector<T, N> reflect(const bmath::Vector<T, N>& v, const bmath::Vector<T, N>& n) {
    return bmath::Vector<T, N>(v - n * (static_cast<T>(2) * bmath::dot(v, n)));
}

inline void write_color(std::ostream& out, const bmath::Vec3d& pixel_color) {  
    auto linear_to_gamma = [&](double linear_component) -> double {
        if (linear_component > 0)
            return std::sqrt(linear_component);

        return 0.0;
    };

    double min = 0.000;
    double max = 0.999;
    auto clamp = [&](double v) {
        if (v < min) return min;
        if (v > max) return max;
        return v;
    };

    double r = linear_to_gamma(pixel_color.x());
    double g = linear_to_gamma(pixel_color.y());
    double b = linear_to_gamma(pixel_color.z());

    int rbyte = int(256 * clamp(r));
    int gbyte = int(256 * clamp(g));
    int bbyte = int(256 * clamp(b));

    out << rbyte << ' ' << gbyte << ' ' << bbyte << '\n';
}
