#pragma once
#include "PixelFractal.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdint>

class Mandelbrot : public PixelFractal {
public:
    explicit Mandelbrot(sf::Vector2u size) : PixelFractal(size) {
        Mandelbrot::reset();
    }

    void reset() override {
        m_camera.centerX = -0.5;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 150;
        m_red = 9.0;
        m_green = 15.0;
        m_blue = 8.5;
        m_colorFreq = 0.02;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Mandelbrot Set (Iter: " + std::to_string(m_maxIter) + ")";
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Color Palette");
        bool paletteChanged = false;

        paletteChanged |= ImGui::SliderScalar("Red coeff",   ImGuiDataType_Double, &m_red,       &m_coeffMin, &m_coeffMax, "%.2f");
        paletteChanged |= ImGui::SliderScalar("Green coeff", ImGuiDataType_Double, &m_green,     &m_coeffMin, &m_coeffMax, "%.2f");
        paletteChanged |= ImGui::SliderScalar("Blue coeff",  ImGuiDataType_Double, &m_blue,      &m_coeffMin, &m_coeffMax, "%.2f");
        paletteChanged |= ImGui::SliderScalar("Frequency",   ImGuiDataType_Double, &m_colorFreq, &m_freqMin,  &m_freqMax,  "%.4f");

        if (ImGui::Button("Default Palette")) {
            m_red = 9.0;
            m_green = 15.0;
            m_blue = 8.5;
            m_colorFreq = 0.02;
            paletteChanged = true;
        }

        if (paletteChanged) {
            m_needsUpdate = true;
        }
    }

protected:
    sf::Color computePixel(double c_re, double c_im) const override {
        double z_re = 0.0;
        double z_im = 0.0;
        int iter = 0;

        while (z_re * z_re + z_im * z_im <= 4.0 && iter < m_maxIter) {
            double next_re = z_re * z_re - z_im * z_im + c_re;
            z_im = 2.0 * z_re * z_im + c_im;
            z_re = next_re;
            ++iter;
        }

        if (iter == m_maxIter) {
            return sf::Color::Black;
        }

        double log_zn = std::log(z_re * z_re + z_im * z_im) / 2.0;
        double nu = std::log(log_zn / std::log(2.0)) / std::log(2.0);
        double smoothIter = iter + 1.0 - nu;
        double t = std::fmod(smoothIter * m_colorFreq, 1.0);
        if (t < 0.0) {
            t += 1.0;
        }

        auto r = static_cast<std::uint8_t>(m_red   * (1.0 - t) * t * t * t * 255.0);
        auto g = static_cast<std::uint8_t>(m_green * (1.0 - t) * (1.0 - t) * t * t * 255.0);
        auto b = static_cast<std::uint8_t>(m_blue  * (1.0 - t) * (1.0 - t) * (1.0 - t) * t * 255.0);
        return sf::Color(r, g, b);
    }

private:
    double m_red = 9.0;
    double m_green = 15.0;
    double m_blue = 8.5;
    double m_colorFreq = 0.02;

    static constexpr double m_coeffMin = 0.0;
    static constexpr double m_coeffMax = 30.0;
    static constexpr double m_freqMin  = 0.001;
    static constexpr double m_freqMax  = 0.2;
};