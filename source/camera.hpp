#pragma once
#include <common.hpp>
#include <etugl.hpp>
#include <bmath.hpp>
#include <matrix.hpp>
#include "common.hpp"

class RTCamera : public etugl::Perspective {
    bmath::Vec3d m_Pixel00Loc;
    bmath::Vec3d m_PixelDeltaU;
    bmath::Vec3d m_PixelDeltaV;

public:
    using etugl::Perspective::Perspective;

    void inizialize() {
        int safe_w = std::max(1, m_Width);
        int safe_h = std::max(1, m_Height);

        auto pos = position();
        bmath::Vec3d center(pos[0], pos[1], pos[2]);

        auto V = view();
        auto P = projection();

        bmath::Vec3d u(V[0][0], V[0][1], V[0][2]);
        bmath::Vec3d v(V[1][0], V[1][1], V[1][2]);
        bmath::Vec3d w(V[2][0], V[2][1], V[2][2]);

        double viewport_height = 2.0 / double(P[1][1]);
        double viewport_width  = viewport_height * (double(safe_w) / double(safe_h));

        auto viewport_u = viewport_width  * u;
        auto viewport_v = viewport_height * -v;

        m_PixelDeltaU = viewport_u / double(safe_w);
        m_PixelDeltaV = viewport_v / double(safe_h);

        auto viewport_upper_left = center - w - viewport_u / 2.0 - viewport_v / 2.0;
        m_Pixel00Loc = viewport_upper_left + 0.5 * (m_PixelDeltaU + m_PixelDeltaV);
    }

    [[nodiscard]] Ray get_ray(int i, int j) const {
        double offset_x = bmath::random<double>() - 0.5;
        double offset_y = bmath::random<double>() - 0.5;

        auto pixel_sample = m_Pixel00Loc
                          + ((i + offset_x) * m_PixelDeltaU)
                          + ((j + offset_y) * m_PixelDeltaV);

        auto pos = position();
        bmath::Vec3d origin(pos[0], pos[1], pos[2]);

        return Ray{origin, pixel_sample - origin};
    }

};

