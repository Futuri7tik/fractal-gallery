#pragma once
#include "PixelFractal.hpp"
#include <cstdio>

class Julia : public PixelFractal {
public:
    explicit Julia(sf::Vector2u size) : PixelFractal(size) {
        Julia::reset();
    }

    void reset() override {
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 4.0 / m_size.x; // Как scale_x = 4.0f / (WIDTH * zoom) в julia.c
        m_maxIter = 150;
        m_reC = -0.7;
        m_imC = 0.27015;
        m_red = 9.0;
        m_green = 15.0;
        m_blue = 8.5;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        char buf[128];
        std::snprintf(buf, sizeof(buf),
                      "Julia Set (c = %.4f %+.4fi | Iter: %d)",
                      m_reC, m_imC, m_maxIter);
        return buf;
    }

    void setConstant(double re_c, double im_c) {
        m_reC = re_c;
        m_imC = im_c;
        m_needsUpdate = true;
    }

    void setColorCoeffs(double red, double green, double blue) {
        m_red = red;
        m_green = green;
        m_blue = blue;
        m_needsUpdate = true;
    }

    void handleEvent(const sf::Event& event) override {
        PixelFractal::handleEvent(event);

        // Интерактивное изменение константы c (стрелки Left/Right и A/D или пресеты)
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            constexpr double step = 0.01;
            if (key->code == sf::Keyboard::Key::Left) {
                m_reC -= step;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::Right) {
                m_reC += step;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::W) {
                m_imC += step;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::S) {
                m_imC -= step;
                m_needsUpdate = true;
            }
        }
    }

protected:
    sf::Color computePixel(double re_z, double im_z) const override {
        int iterations = 0;
        double re_z2 = re_z * re_z;
        double im_z2 = im_z * im_z;
        double prod = re_z * im_z;

        // Оптимизированный цикл из julia_iterations (3 умножения вместо 4)
        while (re_z2 + im_z2 < 4.0 && iterations < m_maxIter) {
            im_z = prod + prod + m_imC;
            re_z = re_z2 - im_z2 + m_reC;

            re_z2 = re_z * re_z;
            im_z2 = im_z * im_z;
            prod = re_z * im_z;
            ++iterations;
        }

        if (iterations == m_maxIter) {
            return sf::Color::Black;
        }

        // Раскраска из get_color_julia
        const double t = static_cast<double>(iterations) / static_cast<double>(m_maxIter);
        const double oneMinusT = 1.0 - t;

        auto r = static_cast<std::uint8_t>(m_red   * oneMinusT * t * t * t * 255.0);
        auto g = static_cast<std::uint8_t>(m_green * oneMinusT * oneMinusT * t * t * 255.0);
        auto b = static_cast<std::uint8_t>(m_blue  * oneMinusT * oneMinusT * oneMinusT * t * 255.0);

        return sf::Color(r, g, b, 255);
    }

private:
    double m_reC = -0.7;
    double m_imC = 0.27015;
    double m_red = 9.0;
    double m_green = 15.0;
    double m_blue = 8.5;
};