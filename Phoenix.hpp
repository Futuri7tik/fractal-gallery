#pragma once
#include "PixelFractal.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdint>

class Phoenix : public PixelFractal {
public:
    explicit Phoenix(sf::Vector2u size) : PixelFractal(size) {
        Phoenix::reset();
    }

    void reset() override {
        PixelFractal::reset();
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 150;
        m_p = 0.56667;
        m_q = -0.5;
        m_animateParams = false;
        m_animTime = 0.0;
        m_palette.type = PaletteType::Fire;
        m_palette.phase = 0.0;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Phoenix Fractal (p=" + std::to_string(m_p).substr(0, 6) +
               ", q=" + std::to_string(m_q).substr(0, 6) +
               ", Iter: " + std::to_string(m_maxIter) + ")";
    }

    void update(float dt) override {
        PixelFractal::update(dt);
        if (m_animateParams) {
            m_animTime += static_cast<double>(dt) * static_cast<double>(m_animSpeed);
            m_p = 0.56667 + 0.15 * std::sin(m_animTime);
            m_q = -0.5 + 0.15 * std::cos(m_animTime * 0.8);
            m_needsUpdate = true;
        }
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Phoenix Parameters");

        float p = static_cast<float>(m_p);
        if (ImGui::SliderFloat("Parameter p", &p, -2.0f, 2.0f, "%.5f")) {
            m_p = static_cast<double>(p);
            m_needsUpdate = true;
        }

        float q = static_cast<float>(m_q);
        if (ImGui::SliderFloat("Parameter q", &q, -2.0f, 2.0f, "%.5f")) {
            m_q = static_cast<double>(q);
            m_needsUpdate = true;
        }

        ImGui::Checkbox("Animate p & q", &m_animateParams);
        if (m_animateParams) {
            ImGui::SliderFloat("Anim Speed", &m_animSpeed, 0.1f, 3.0f, "%.2f");
        }

        ImGui::Text("Formula: z_{n+1} = z_n^2 + p*Re(z_n) + q");
        ImGui::Text("Classic: p=0.56667, q=-0.5");

        if (ImGui::Button("Classic Phoenix")) {
            m_p = 0.56667;
            m_q = -0.5;
            m_needsUpdate = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Julia-like")) {
            m_p = -0.4;
            m_q = 0.6;
            m_needsUpdate = true;
        }

        drawPaletteSelectorGui(false);
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = c_re;
        double z_im = c_im;
        int iter = 0;

        while (z_re * z_re + z_im * z_im <= 4.0 && iter < m_maxIter) {
            double next_re = z_re * z_re - z_im * z_im + m_p * z_re + m_q;
            double next_im = 2.0 * z_re * z_im;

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
        double t = std::fmod(smoothIter * 0.02, 1.0);
        if (t < 0.0) t += 1.0;

        return FractalPalette::sample(t, m_palette);
    }

private:
    double m_p = 0.56667;
    double m_q = -0.5;
    bool m_animateParams = false;
    float m_animSpeed = 1.0f;
    double m_animTime = 0.0;
};