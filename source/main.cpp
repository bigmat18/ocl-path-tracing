#include <cstdlib>
#include <iostream>
#include <memory>

#include "common.hpp"
#include "entity.hpp"
#include "material.hpp"
#include "scene.hpp"

int main(void) {
    constexpr uint32_t width = 400;
    constexpr uint32_t height = 400;

    SceneProps props{
        .Background = bmath::Vec3d(0.0, 0.0, 0.0),
        .Width = width,
        .Height = height,
        .MaxDepth = 50,
        .SamplesPerPixel = 100
    };

    Scene scene(props);

    auto red   = std::make_shared<Lambertian>(bmath::Vec3d(0.65, 0.05, 0.05));
    auto white = std::make_shared<Lambertian>(bmath::Vec3d(0.73, 0.73, 0.73));
    auto green = std::make_shared<Lambertian>(bmath::Vec3d(0.12, 0.45, 0.15));
    auto metal = std::make_shared<Metal>(bmath::Vec3d(0.8, 0.85, 0.88), 0.05);
    auto glass = std::make_shared<Dieletric>(1.5);
    auto light = std::make_shared<Diffuse>(bmath::Vec3d(15.0, 15.0, 15.0));

    scene.add(std::make_unique<Quad>(bmath::Vec3d(-2.0, -2.0, -8.8), bmath::Vec3d(0.0, 0.0, 4.0),  bmath::Vec3d(0.0, 4.0, 0.0), green)); // left
    scene.add(std::make_unique<Quad>(bmath::Vec3d( 2.0, -2.0, -4.8), bmath::Vec3d(0.0, 0.0, -4.0), bmath::Vec3d(0.0, 4.0, 0.0), red));   // right
    scene.add(std::make_unique<Quad>(bmath::Vec3d(-2.0, -2.0, -4.8), bmath::Vec3d(4.0, 0.0, 0.0),  bmath::Vec3d(0.0, 0.0, -4.0), white)); // floor
    scene.add(std::make_unique<Quad>(bmath::Vec3d(-2.0,  2.0, -8.8), bmath::Vec3d(4.0, 0.0, 0.0),  bmath::Vec3d(0.0, 0.0, 4.0), white)); // ceiling
    scene.add(std::make_unique<Quad>(bmath::Vec3d(-2.0, -2.0, -8.8), bmath::Vec3d(4.0, 0.0, 0.0),  bmath::Vec3d(0.0, 4.0, 0.0), white)); // back

    scene.add(std::make_unique<Quad>(bmath::Vec3d(-0.6, 1.999, -7.4), bmath::Vec3d(1.2, 0.0, 0.0), bmath::Vec3d(0.0, 0.0, 1.2), light));

    auto tall_box = make_box(bmath::Vec3d(-1.25, -2.0, -8.0), 1.2, 2.4, 1.2, metal);
    tall_box->rotate(bmath::radians(15.0), bmath::Vec3d(0.0, 1.0, 0.0));
    scene.add(std::move(tall_box));

    auto short_box = make_box(bmath::Vec3d(0.05, -2.0, -6.8), 1.2, 1.2, 1.2, white);
    short_box->rotate(bmath::radians(-18.0), bmath::Vec3d(0.0, 1.0, 0.0));
    scene.add(std::move(short_box));

    scene.add(std::make_unique<Sphere>(bmath::Vec3d(0.65, -0.25, -6.2), 0.55, glass));

    std::cout << "P3\n" << width << ' ' << height << "\n255\n";
    for (uint32_t j = 0; j < height; ++j) {
        std::clog << "\rScanlines remaining: " << (height - j) << ' ' << std::flush;
        for (uint32_t i = 0; i < width; ++i) {
            bmath::Vec3d pixel_color = scene.get_scene_color(i, j);
            write_color(std::cout, pixel_color);
        }
    }
    std::clog << "\rDone.                         \n";

    return EXIT_SUCCESS;
}
