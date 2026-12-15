#pragma once
#include "PixelFractal.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdint>
#include <vector>

class Newton : public PixelFractal {
public:
    explicit Newton(sf::Vector2u size) : PixelFractal(size) {
        Newton::reset();
    }

    void reset() override {
        PixelFractal::reset();
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 100;
        m_degree = 3;
        m_baseColor = sf::Color(0, 0, 200);
        m_gradientColor = sf::Color(255, 255, 200);
        m_animateDegree = false;
        m_degreeTimer = 0.0f;
        generateRoots();
        generatePalette();
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Newton Fractal (z^" + std::to_string(m_degree) +
               "-1, Iter: " + std::to_string(m_maxIter) + ")";
    }

    void update(float dt) override {
        PixelFractal::update(dt);
        if (m_animateDegree) {
            m_degreeTimer += dt;
            if (m_degreeTimer >= m_degreeInterval) {
                m_degreeTimer = 0.0f;
                m_degree = (m_degree >= 12) ? 2 : m_degree + 1;
                generateRoots();
                generatePalette();
                m_needsUpdate = true;
            }
        }
    }

    void setColorParams(sf::Color base, sf::Color gradient) {
        m_baseColor = base;
        m_gradientColor = gradient;
        generatePalette();
        m_needsUpdate = true;
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Newton Parameters");

        int degree = m_degree;
        if (ImGui::SliderInt("Polynomial Degree (n)", &degree, 2, 12)) {
            m_degree = degree;
            generateRoots();
            generatePalette();
            m_needsUpdate = true;
        }
        ImGui::Checkbox("Animate Degree", &m_animateDegree);
        if (m_animateDegree) {
            ImGui::SliderFloat("Step Interval (s)", &m_degreeInterval, 0.2f, 3.0f, "%.2f");
        }
        ImGui::Text("Equation: z^%d - 1 = 0", m_degree);
        ImGui::Text("Roots: %d (on unit circle)", m_degree);

        ImGui::SeparatorText("Newton Colors");
        float baseRgb[3] = {
            m_baseColor.r / 255.f,
            m_baseColor.g / 255.f,
            m_baseColor.b / 255.f
        };
        float gradRgb[3] = {
            m_gradientColor.r / 255.f,
            m_gradientColor.g / 255.f,
            m_gradientColor.b / 255.f
        };

        bool changed = false;
        if (ImGui::ColorEdit3("Base Color", baseRgb)) {
            m_baseColor.r = static_cast<std::uint8_t>(baseRgb[0] * 255.f);
            m_baseColor.g = static_cast<std::uint8_t>(baseRgb[1] * 255.f);
            m_baseColor.b = static_cast<std::uint8_t>(baseRgb[2] * 255.f);
            generatePalette();
            changed = true;
        }
        if (ImGui::ColorEdit3("Gradient Color", gradRgb)) {
            m_gradientColor.r = static_cast<std::uint8_t>(gradRgb[0] * 255.f);
            m_gradientColor.g = static_cast<std::uint8_t>(gradRgb[1] * 255.f);
            m_gradientColor.b = static_cast<std::uint8_t>(gradRgb[2] * 255.f);
            generatePalette();
            changed = true;
        }

        if (ImGui::Button("Default Colors")) {
            m_baseColor = sf::Color(0, 0, 200);
            m_gradientColor = sf::Color(255, 255, 200);
            generatePalette();
            changed = true;
        }

        drawPaletteAnimationGui();

        if (changed) {
            m_needsUpdate = true;
        }
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = c_re;
        double z_im = c_im;

        constexpr double eps = 1e-6;
        int root_num = -1;
        int iterations = 0;

        for (iterations = 0; iterations < m_maxIter; ++iterations) {
            double r = std::sqrt(z_re * z_re + z_im * z_im);
            if (r < 1e-10) break;

            double theta = std::atan2(z_im, z_re);

            double r_pow = std::pow(r, m_degree - 1);
            double theta_pow = (m_degree - 1) * theta;
            double z_pow_re = r_pow * std::cos(theta_pow);
            double z_pow_im = r_pow * std::sin(theta_pow);

            double z_n_re = z_pow_re * z_re - z_pow_im * z_im;
            double z_n_im = z_pow_re * z_im + z_pow_im * z_re;

            double f_re = z_n_re - 1.0;
            double f_im = z_n_im;

            double fp_re = m_degree * z_pow_re;
            double fp_im = m_degree * z_pow_im;

            double denom = fp_re * fp_re + fp_im * fp_im;
            if (denom < 1e-20) break;

            double quot_re = (f_re * fp_re + f_im * fp_im) / denom;
            double quot_im = (f_im * fp_re - f_re * fp_im) / denom;

            double next_re = z_re - quot_re;
            double next_im = z_im - quot_im;

            for (int rIdx = 0; rIdx < m_degree; ++rIdx) {
                double diff_re = next_re - m_roots[rIdx].first;
                double diff_im = next_im - m_roots[rIdx].second;
                if (diff_re * diff_re + diff_im * diff_im < eps * eps) {
                    root_num = rIdx;
                    return colorize(iterations, root_num);
                }
            }

            z_re = next_re;
            z_im = next_im;
        }

        return sf::Color::Black;
    }

private:
    void generateRoots() {
        m_roots.clear();
        m_roots.reserve(m_degree);
        constexpr double twoPi = 6.28318530717958647692;
        for (int k = 0; k < m_degree; ++k) {
            double angle = twoPi * k / m_degree;
            m_roots.emplace_back(std::cos(angle), std::sin(angle));
        }
    }

    void generatePalette() {
        m_palette.clear();
        m_palette.reserve(m_degree);
        for (int k = 0; k < m_degree; ++k) {
            double rootFactor = (k + 1) / static_cast<double>(m_degree);
            auto r_base = static_cast<std::uint8_t>(m_baseColor.r * rootFactor);
            auto g_base = static_cast<std::uint8_t>(m_baseColor.g * rootFactor);
            auto b_base = static_cast<std::uint8_t>(m_baseColor.b);
            m_palette.emplace_back(r_base, g_base, b_base);
        }
    }

    sf::Color colorize(int iter, int root) const {
        double t = iter / 30.0;
        if (t > 1.0) t = 1.0;

        auto r_base = m_palette[root].r;
        auto g_base = m_palette[root].g;
        auto b_base = m_palette[root].b;

        auto r = static_cast<std::uint8_t>(r_base + (m_gradientColor.r - r_base) * t);
        auto g = static_cast<std::uint8_t>(g_base + (m_gradientColor.g - g_base) * t);
        auto b = static_cast<std::uint8_t>(b_base + (m_gradientColor.b - b_base) * t);

        sf::Color c(r, g, b, 255);
        if (m_animatePalette) {
            PaletteSettings ps;
            ps.type = PaletteType::Ocean;
            ps.phase = PixelFractal::m_palette.phase;
            c = FractalPalette::sample(t * 0.5 + static_cast<double>(root) / m_degree, ps);
        }
        return c;
    }

    int m_degree = 3;
    bool m_animateDegree = false;
    float m_degreeInterval = 0.8f;
    float m_degreeTimer = 0.0f;
    std::vector<std::pair<double, double>> m_roots;
    std::vector<sf::Color> m_palette;
    sf::Color m_baseColor{0, 0, 200};
    sf::Color m_gradientColor{255, 255, 200};
};