#pragma once 

#include <cstdint>
#include <limits>
#include <memory>
#include <vector>
#include <bmath.hpp>

#include "material.hpp"
#include "entity.hpp"
#include "camera.hpp"

struct SceneProps {
    bmath::Vec3d Background{0.0, 0.0, 0.0};
    uint32_t Width;
    uint32_t Height;
    uint32_t MaxDepth;
    uint32_t SamplesPerPixel;
};

class Scene {
    std::vector<std::unique_ptr<Entity>> m_Entities;

    RTCamera m_Camera;
    SceneProps m_Props;

public:

    Scene(const SceneProps& props) : m_Props(props) {
        m_Camera.width() = props.Width;
        m_Camera.height() = props.Height;
        m_Camera.inizialize();
    }

    void update_fov(float offset_y) {
        m_Camera.update_fov(offset_y);
        m_Camera.inizialize();
    }

    bmath::Vec3d get_scene_color(uint32_t i, uint32_t j) const {
        bmath::Vec3d color(0.0, 0.0, 0.0);
        for (uint32_t sample = 0; sample < m_Props.SamplesPerPixel; sample++) {
            auto ray = m_Camera.get_ray(i, j);
            color += get_scene_color(ray, static_cast<int>(m_Props.MaxDepth));
        }
        return color / static_cast<double>(m_Props.SamplesPerPixel);
    }

    void add(std::unique_ptr<Entity> entity) {
        m_Entities.push_back(std::move(entity));
    }

private:
    bmath::Vec3d get_scene_color(const Ray& ray, int depth) const {

        if (depth <= 0)
            return bmath::Vec3d(0.0, 0.0, 0.0);

        HitRecord record;
        HitRecord closest_rec;
        bool hit_anything = false;
        double closest_so_far = std::numeric_limits<double>::infinity();

        for (const auto& obj : m_Entities) {
            if (obj->hit(ray, record, {0.001, closest_so_far})) {
                hit_anything = true;
                closest_so_far = record.distance;
                closest_rec = record;
            }
        }

        if (!hit_anything)
            return m_Props.Background;

        Ray scattered;
        bmath::Vec3d attenuation;
        bmath::Vec3d color_from_emission = closest_rec.material
            ? closest_rec.material->emitted(closest_rec.u, closest_rec.v, closest_rec.point)
            : bmath::Vec3d(0.0, 0.0, 0.0);

        if (!closest_rec.material || !closest_rec.material->scatter(ray, closest_rec, attenuation, scattered)) {
            return color_from_emission;
        }

        bmath::Vec3d bounce = get_scene_color(scattered, depth - 1);
        bmath::Vec3d color_from_scatter(
            attenuation.x() * bounce.x(),
            attenuation.y() * bounce.y(),
            attenuation.z() * bounce.z()
        );

        return color_from_emission + color_from_scatter;
    }
};
