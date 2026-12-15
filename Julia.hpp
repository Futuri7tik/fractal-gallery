#pragma once
#include "PixelFractal.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <cstdint>

class Julia : public PixelFractal {
public:
    explicit Julia(sf::Vector2u size) : PixelFractal(size) {
        Julia::reset();
    }

    void reset() override {
        PixelFractal::reset();
        m_camera.centerX = 0.0;
        m_camera.centerY = 0.0;
        m_camera.scale = 4.0 / m_size.x;
        m_maxIter = 150;
        m_reC = -0.7;
        m_imC = 0.27015;
        m_animateC = false;
        m_cTime = 0.0;
        m_palette.type = PaletteType::Classic;
        m_palette.redCoeff = 9.0;
        m_palette.greenCoeff = 15.0;
        m_palette.blueCoeff = 8.5;
        m_palette.phase = 0.0;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        char buf[128];
        std::snprintf(buf, sizeof(buf),
                      "Julia Set (c = %.4f %+.4fi | Iter: %d)",
                      m_reC, m_imC, m_maxIter);
        return buf;
    }

    void update(float dt) override {
        PixelFractal::update(dt);
        if (m_animateC) {
            m_cTime += static_cast<double>(dt) * static_cast<double>(m_cAnimSpeed);
            m_reC = -0.72 + static_cast<double>(m_cAnimRadius) * std::cos(m_cTime);
            m_imC =  0.18 + static_cast<double>(m_cAnimRadius) * std::sin(m_cTime * 1.3);
            m_needsUpdate = true;
        }
    }

    void setConstant(double re_c, double im_c) {
        m_reC = re_c;
        m_imC = im_c;
        m_needsUpdate = true;
    }

    void setColorCoeffs(double red, double green, double blue) {
        m_palette.type = PaletteType::Classic;
        m_palette.redCoeff = red;
        m_palette.greenCoeff = green;
        m_palette.blueCoeff = blue;
        m_needsUpdate = true;
    }

    void drawGui() override {
        PixelFractal::drawGui();

        ImGui::SeparatorText("Julia Constant (c)");
        bool cChanged = false;
        cChanged |= ImGui::SliderScalar("Re(c)", ImGuiDataType_Double, &m_reC, &m_cMin, &m_cMax, "%.5f");
        cChanged |= ImGui::SliderScalar("Im(c)", ImGuiDataType_Double, &m_imC, &m_cMin, &m_cMax, "%.5f");

        ImGui::Checkbox("Animate c", &m_animateC);
        if (m_animateC) {
            ImGui::SliderFloat("Orbit Speed", &m_cAnimSpeed, 0.1f, 3.0f, "%.2f");
            ImGui::SliderFloat("Orbit Radius", &m_cAnimRadius, 0.02f, 0.6f, "%.2f");
        }

        if (ImGui::Button("Preset: -0.7 + 0.27015i")) {
            m_reC = -0.7;
            m_imC = 0.27015;
            cChanged = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Preset: Dendrite")) {
            m_reC = 0.0;
            m_imC = 1.0;
            cChanged = true;
        }
        if (ImGui::Button("Preset: Rabbit")) {
            m_reC = -0.123;
            m_imC = 0.745;
            cChanged = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Preset: Dragon")) {
            m_reC = -0.8;
            m_imC = 0.156;
            cChanged = true;
        }

        if (cChanged) {
            m_needsUpdate = true;
        }

        drawPaletteSelectorGui(false);
    }

    void handleEvent(const sf::Event& event) override {
        PixelFractal::handleEvent(event);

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

        const double t = static_cast<double>(iterations) / static_cast<double>(m_maxIter);
        return FractalPalette::sample(t, m_palette);
    }

private:
    double m_reC = -0.7;
    double m_imC = 0.27015;
    bool m_animateC = false;
    float m_cAnimSpeed = 0.8f;
    float m_cAnimRadius = 0.25f;
    double m_cTime = 0.0;

    static constexpr double m_cMin = -2.0;
    static constexpr double m_cMax =  2.0;
};