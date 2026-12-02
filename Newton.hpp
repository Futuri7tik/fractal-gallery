#pragma once
#include "PixelFractal.hpp"
#include <cmath>

class Newton : public PixelFractal {
public:
    explicit Newton(sf::Vector2u size) : PixelFractal(size) {
        Newton::reset();
    }

    void reset() override {
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 100;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Newton Fractal (z³-1, Iter: " + std::to_string(m_maxIter) + ")";
    }

    void setColorParams(sf::Color base, sf::Color gradient) {
        m_baseColor = base;
        m_gradientColor = gradient;
        m_needsUpdate = true;
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = c_re;
        double z_im = c_im;

        static constexpr double roots[3][2] = {
            {1.0, 0.0},
            {-0.5, -0.8660254037844386},  // -sqrt(3)/2
            {-0.5,  0.8660254037844386}   //  sqrt(3)/2
        };

        constexpr double eps = 1e-6;
        int root_num = -1;
        int iterations = 0;

        for (iterations = 0; iterations < m_maxIter; ++iterations) {
            double re2 = z_re * z_re;
            double im2 = z_im * z_im;
            double r2 = re2 + im2;

            if (r2 == 0.0) break;

            double denom_re = 3.0 * (re2 - im2);
            double denom_im = 6.0 * z_re * z_im;
            double denom = denom_re * denom_re + denom_im * denom_im;

            double next_re = (2.0 / 3.0) * z_re + denom_re / denom;
            double next_im = (2.0 / 3.0) * z_im - denom_im / denom;

            for (int r = 0; r < 3; ++r) {
                double diff_re = next_re - roots[r][0];
                double diff_im = next_im - roots[r][1];

                if (diff_re * diff_re + diff_im * diff_im < eps * eps) {
                    root_num = r;
                    return colorize(iterations, root_num);
                }
            }

            z_re = next_re;
            z_im = next_im;
        }

        return sf::Color::Black;
    }

private:
    sf::Color colorize(int iter, int root) const {
        double t = iter / 30.0;
        if (t > 1.0) t = 1.0;

        double rootFactor = (root + 1) / 3.0;

        auto r_base = static_cast<unsigned char>(m_baseColor.r * rootFactor);
        auto g_base = static_cast<unsigned char>(m_baseColor.g * rootFactor);
        auto b_base = static_cast<unsigned char>(m_baseColor.b);

        // Интерполяция к градиентному цвету
        auto r = static_cast<unsigned char>(r_base + (m_gradientColor.r - r_base) * t);
        auto g = static_cast<unsigned char>(g_base + (m_gradientColor.g - g_base) * t);
        auto b = static_cast<unsigned char>(b_base + (m_gradientColor.b - b_base) * t);

        return {r, g, b};
    }

    sf::Color m_baseColor{0, 0, 200};
    sf::Color m_gradientColor{255, 255, 200};
};