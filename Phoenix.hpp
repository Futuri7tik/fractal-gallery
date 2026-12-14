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
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 150;
        m_p = 0.56667;
        m_q = -0.5;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Phoenix Fractal (p=" + std::to_string(m_p).substr(0, 6) +
               ", q=" + std::to_string(m_q).substr(0, 6) +
               ", Iter: " + std::to_string(m_maxIter) + ")";
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Phoenix Parameters");

        // SliderFloat вместо SliderDouble (которого нет в ImGui < 1.89)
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
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = c_re;
        double z_im = c_im;
        int iter = 0;

        while (z_re * z_re + z_im * z_im <= 4.0 && iter < m_maxIter) {
            // z_{n+1} = z_n² + p·Re(z_n) + q
            double next_re = z_re * z_re - z_im * z_im + m_p * z_re + m_q;
            double next_im = 2.0 * z_re * z_im;

            z_re = next_re;
            z_im = next_im;
            ++iter;
        }

        if (iter == m_maxIter) {
            return sf::Color::Black;
        }

        // Сглаживание итераций
        double log_zn = std::log(z_re * z_re + z_im * z_im) / 2.0;
        double nu = std::log(log_zn / std::log(2.0)) / std::log(2.0);
        double smoothIter = iter + 1.0 - nu;
        double t = std::fmod(smoothIter * 0.02, 1.0);
        if (t < 0.0) t += 1.0;

        // Огненная палитра (красный → оранжевый → жёлтый)
        auto r = static_cast<std::uint8_t>(255 * std::min(1.0, t * 3.0));
        auto g = static_cast<std::uint8_t>(255 * std::min(1.0, std::max(0.0, t * 3.0 - 1.0)));
        auto b = static_cast<std::uint8_t>(255 * std::min(1.0, std::max(0.0, t * 3.0 - 2.0)));

        return sf::Color(r, g, b);
    }

private:
    double m_p = 0.56667;
    double m_q = -0.5;
};