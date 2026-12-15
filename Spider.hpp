#pragma once
#include "PixelFractal.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdint>

class Spider : public PixelFractal {
public:
    explicit Spider(sf::Vector2u size) : PixelFractal(size) {
        Spider::reset();
    }

    void reset() override {
        PixelFractal::reset();
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 150;
        m_k = 0.5;
        m_animateK = false;
        m_animTime = 0.0;
        m_palette.type = PaletteType::Spider;
        m_palette.phase = 0.0;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Spider Fractal (k=" + std::to_string(m_k).substr(0, 5) +
               ", Iter: " + std::to_string(m_maxIter) + ")";
    }

    void update(float dt) override {
        PixelFractal::update(dt);
        if (m_animateK) {
            m_animTime += static_cast<double>(dt) * static_cast<double>(m_animSpeed);
            m_k = 0.5 + 0.6 * std::sin(m_animTime);
            m_needsUpdate = true;
        }
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Spider Parameters");

        float k = static_cast<float>(m_k);
        if (ImGui::SliderFloat("Coefficient k", &k, -2.0f, 2.0f, "%.3f")) {
            m_k = static_cast<double>(k);
            m_needsUpdate = true;
        }

        ImGui::Checkbox("Animate k", &m_animateK);
        if (m_animateK) {
            ImGui::SliderFloat("Anim Speed", &m_animSpeed, 0.1f, 3.0f, "%.2f");
        }

        ImGui::Text("Formula: z_{n+1} = z_n^2 + c + k*(z_n - z_{n-1})");
        ImGui::Text("Classic: k = 0.5");

        if (ImGui::Button("Classic Spider (k=0.5)")) {
            m_k = 0.5;
            m_needsUpdate = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Mandelbrot-like (k=0)")) {
            m_k = 0.0;
            m_needsUpdate = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Chaotic (k=1.0)")) {
            m_k = 1.0;
            m_needsUpdate = true;
        }

        drawPaletteSelectorGui(false);
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = 0.0;
        double z_im = 0.0;
        double z_prev_re = 0.0;
        double z_prev_im = 0.0;
        int iter = 0;

        while (z_re * z_re + z_im * z_im <= 4.0 && iter < m_maxIter) {
            double z_sq_re = z_re * z_re - z_im * z_im;
            double z_sq_im = 2.0 * z_re * z_im;

            double next_re = z_sq_re + c_re + m_k * (z_re - z_prev_re);
            double next_im = z_sq_im + c_im + m_k * (z_im - z_prev_im);

            z_prev_re = z_re;
            z_prev_im = z_im;
            z_re = next_re;
            z_im = next_im;
            ++iter;
        }

        if (iter == m_maxIter) {
            return sf::Color::Black;
        }

        double log_zn = std::log(z_re * z_re + z_im * z_im) / 2.0;
        double nu = std::log(log_zn / std::log(2.0)) / std::log(2.0);
        double smoothIter = iter + 1.0 - nu;
        double t = std::fmod(smoothIter * 0.025, 1.0);
        if (t < 0.0) t += 1.0;

        return FractalPalette::sample(t, m_palette);
    }

private:
    double m_k = 0.5;
    bool m_animateK = false;
    float m_animSpeed = 1.0f;
    double m_animTime = 0.0;
};