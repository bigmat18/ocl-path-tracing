#pragma once
#include <array>
#include <limits>
#include <bmath.hpp>
#include <logging.hpp>
#include <massert.hpp>
#include <transform.hpp>

#include "common.hpp"
#include "material.hpp"


class Entity {
public:
    virtual ~Entity() = default;

    virtual bool hit(const Ray &ray, HitRecord &record, std::pair<double, double> limit) const = 0;

    virtual Entity &translate(const bmath::Vec3d& vec) = 0;

    virtual Entity &rotate(double angleRad, const bmath::Vec3d& vec) = 0;

    virtual Entity &scale(const bmath::Vec3d& vec) = 0;
};

class Sphere : public Entity {
    bmath::Vec3d m_Center;
    double m_Radius;
    std::shared_ptr<Material> m_Material;

public:
    Sphere(const bmath::Vec3d &center, double radius,
           std::shared_ptr<Material> material = nullptr)
        : m_Center(center), m_Radius(radius), m_Material(std::move(material)) {}

    bool hit(const Ray &ray, HitRecord &record,
             std::pair<double, double> limit) const override
    {
        bmath::Vec3d oc = m_Center - ray.origin;
        auto a = bmath::dot(ray.direction, ray.direction);
        auto h = dot(ray.direction, oc);
        auto c = oc.length_squared() - m_Radius * m_Radius;
        auto discriminant = h * h - a * c;

        if (discriminant < 0)
          return false;

        auto sqrtd = std::sqrt(discriminant);

        auto root = (h - sqrtd) / a;
        if (root <= limit.first || limit.second <= root) {
          root = (h + sqrtd) / a;
          if (root <= limit.first || limit.second <= root)
            return false;
        }


        record.distance = root;
        record.point = ray.at(record.distance);
        record.material = m_Material;

        bmath::Vec3d outward_normal = (record.point - m_Center) / m_Radius;
        record.set_face_normal(ray, outward_normal);

        return true;
    }

    Sphere &translate(const bmath::Vec3d& vec) override { 
        m_Center += vec;
        return *this;
    }

    Sphere &rotate(double angleRad, const bmath::Vec3d& vec) override { 
        core::logging::warn("rotate() not supported for sphere");
        return *this; 
    }

    Sphere &scale(const bmath::Vec3d& vec) override { 
        massert((vec.x() == vec.y() && vec.y() == vec.z()), 
                "Sphere supports only uniform scale");
        m_Radius *= std::abs(vec.x());
        return *this; 
    }
};

class Quad : public Entity {
    bmath::Vec3d m_Q;   // starting point
    bmath::Vec3d m_U;   // Q+U the first side
    bmath::Vec3d m_V;   // Q+V the second side
   
    // Member 'to cache' the planar values 
    bmath::Vec3d m_Normal;   // the normal vector
    double m_D;              // the D component of the eqution
    bmath::Vec3d m_W;        // value to check if we are inside quad

    std::shared_ptr<Material> m_Material;

public:
    Quad(const bmath::Vec3d& Q, const bmath::Vec3d& u, const bmath::Vec3d& v, std::shared_ptr<Material> mat)
      : m_Q(Q), m_U(u), m_V(v), m_Material(mat)
    {
        set_planar_values();
    }

    bool hit(const Ray &ray, HitRecord &record,
        std::pair<double, double> limit) const override 
    {
        auto denom = bmath::dot(m_Normal, ray.direction);
        if (std::fabs(denom) < 1e-8)
            return false;

        auto t = (m_D - bmath::dot(m_Normal, ray.origin)) / denom;
        if (t < limit.first || t > limit.second)
            return false;

        // Determine if the hit point lies within the planar shape using plane coordinates
        auto intersection = ray.at(t);
        auto planar_hit_point = intersection - m_Q;
        auto alpha = bmath::dot(m_W, bmath::cross(planar_hit_point, m_V));
        auto beta = bmath::dot(m_W, bmath::cross(m_U, planar_hit_point));

        if (!is_interior(alpha, beta, record))
            return false;

        record.distance = t;
        record.point = ray.at(t);
        record.material = m_Material;
        record.set_face_normal(ray, m_Normal);

        return true;
    }

    Quad &translate(const bmath::Vec3d& vec) override { 
        m_Q += vec;

        set_planar_values();
        return *this;
    }

    Quad &rotate(double angleRad, const bmath::Vec3d& axis) override { 
        auto center = m_Q + 0.5 * (m_U + m_V);
        return rotate_around(angleRad, axis, center);
    }

    Quad &rotate_around(double angleRad, const bmath::Vec3d& axis, const bmath::Vec3d& pivot) {
        auto M = bmath::rotate(angleRad, axis);

        auto q_rel = m_Q - pivot;
        auto Q = M * bmath::Vec4d(q_rel.x(), q_rel.y(), q_rel.z(), 0.0);
        auto U = M * bmath::Vec4d(m_U.x(), m_U.y(), m_U.z(), 0.0);
        auto V = M * bmath::Vec4d(m_V.x(), m_V.y(), m_V.z(), 0.0);

        m_Q = pivot + bmath::Vec3d(Q.x(), Q.y(), Q.z());
        m_U = bmath::Vec3d(U.x(), U.y(), U.z());
        m_V = bmath::Vec3d(V.x(), V.y(), V.z());

        set_planar_values();
        return *this;
    }

    Quad &scale(const bmath::Vec3d& vec) override { 
        if (vec.z() != 1)
            core::logging::warn("scale() for Quad only support 2D");

        m_U *= vec.x();
        m_V *= vec.y();

        set_planar_values();
        return *this; 
    }

private:

    inline void set_planar_values() {
        auto n = bmath::cross(m_U, m_V);
        m_Normal = bmath::normalize(n); 
        m_D = bmath::dot(m_Normal, m_Q);
        m_W = n / bmath::dot(n, n);
    }

    bool is_interior(double a, double b, HitRecord& rec) const {
        if (a < 0.0 || a > 1.0 || b < 0.0 || b > 1.0)
            return false;

        rec.u = a;
        rec.v = b;
        return true;
    }
};

class Box : public Entity {
    bmath::Vec3d m_Center;
    std::array<Quad, 6> m_Sides;

    static std::array<Quad, 6> build_sides(const bmath::Vec3d& a,
                                           double width, double height, double depth,
                                           const std::shared_ptr<Material>& mat)
    {
        bmath::Vec3d b = a + bmath::Vec3d(width, height, depth);
        bmath::Vec3d dx(width, 0.0, 0.0);
        bmath::Vec3d dy(0.0, height, 0.0);
        bmath::Vec3d dz(0.0, 0.0, depth);

        return {
            Quad(bmath::Vec3d(a.x(), a.y(), b.z()),  dx,  dy, mat), // front
            Quad(bmath::Vec3d(b.x(), a.y(), b.z()), -dz,  dy, mat), // right
            Quad(bmath::Vec3d(b.x(), a.y(), a.z()), -dx,  dy, mat), // back
            Quad(bmath::Vec3d(a.x(), a.y(), a.z()),  dz,  dy, mat), // left
            Quad(bmath::Vec3d(a.x(), b.y(), b.z()),  dx, -dz, mat), // top
            Quad(bmath::Vec3d(a.x(), a.y(), a.z()),  dx,  dz, mat)  // bottom
        };
    }

public:
    Box(const bmath::Vec3d& min_corner,
        double width, double height, double depth,
        std::shared_ptr<Material> mat)
        : m_Center(min_corner + 0.5 * bmath::Vec3d(width, height, depth)),
          m_Sides(build_sides(min_corner, width, height, depth, mat)) {}

    bool hit(const Ray &ray, HitRecord &record,
             std::pair<double, double> limit) const override
    {
        HitRecord temp_rec;
        bool hit_anything = false;
        double closest_so_far = limit.second;

        for (const auto& side : m_Sides) {
            if (side.hit(ray, temp_rec, {limit.first, closest_so_far})) {
                hit_anything = true;
                closest_so_far = temp_rec.distance;
                record = temp_rec;
            }
        }
        return hit_anything;
    }

    Box &translate(const bmath::Vec3d& vec) override {
        m_Center += vec;
        for (auto& side : m_Sides)
            side.translate(vec);
        return *this;
    }

    Box &rotate(double angleRad, const bmath::Vec3d& axis) override {
        for (auto& side : m_Sides)
            side.rotate_around(angleRad, axis, m_Center);
        return *this;
    }

    Box &scale(const bmath::Vec3d& vec) override {
        core::logging::warn("scale() not supported for Box after construction");
        return *this;
    }
};

inline std::unique_ptr<Box> make_box(const bmath::Vec3d& min_corner,
                                     double width, double height, double depth,
                                     std::shared_ptr<Material> mat)
{
    return std::make_unique<Box>(min_corner, width, height, depth, std::move(mat));
}
