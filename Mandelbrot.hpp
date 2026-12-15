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
        PixelFractal::reset();
        m_camera.centerX = -0.5;
        m_camera.centerY = 0.0;
        m_camera.scale = 3.0 / m_size.x;
        m_maxIter = 150;
        m_palette.type = PaletteType::Classic;
        m_palette.redCoeff = 9.0;
        m_palette.greenCoeff = 15.0;
        m_palette.blueCoeff = 8.5;
        m_palette.frequency = 0.02;
        m_palette.phase = 0.0;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Mandelbrot Set (Iter: " + std::to_string(m_maxIter) + ")";
    }

    void drawGui() override {
        PixelFractal::drawGui();
        drawPaletteSelectorGui(true);

        if (ImGui::Button("Default Palette")) {
            m_palette.type = PaletteType::Classic;
            m_palette.redCoeff = 9.0;
            m_palette.greenCoeff = 15.0;
            m_palette.blueCoeff = 8.5;
            m_palette.frequency = 0.02;
            m_palette.phase = 0.0;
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
        double t = std::fmod(smoothIter * m_palette.frequency, 1.0);
        if (t < 0.0) {
            t += 1.0;
        }

        return FractalPalette::sample(t, m_palette);
    }
};