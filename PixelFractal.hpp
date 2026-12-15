#pragma once
#include "Fractal.hpp"
#include "FractalPalette.hpp"
#include "Camera.hpp"
#include <algorithm>
#include <cstdint>
#include <thread>
#include <vector>

class PixelFractal : public Fractal {
public:
    explicit PixelFractal(sf::Vector2u size)
        : Fractal(size),
          m_image(size, sf::Color::Black),
          m_texture(size),
          m_sprite(m_texture) {
        m_camera.scale = 3.0 / size.x;
    }

    void update(float dt) override {
        if (m_camera.update(dt)) {
            m_needsUpdate = true;
        }
        stepPaletteAnimation(dt, m_palette.phase);
    }

    void generate() override {
        if (!m_needsUpdate) return;

        unsigned int numThreads = std::thread::hardware_concurrency();
        if (numThreads == 0) numThreads = 4;

        std::vector<std::thread> workers;
        workers.reserve(numThreads);
        unsigned int rowsPerThread = m_size.y / numThreads;

        for (unsigned int t = 0; t < numThreads; ++t) {
            unsigned int startY = t * rowsPerThread;
            unsigned int endY = (t == numThreads - 1) ? m_size.y : startY + rowsPerThread;

            workers.emplace_back([this, startY, endY]() {
                for (unsigned int y = startY; y < endY; ++y) {
                    double im = m_camera.centerY + (static_cast<double>(y) - m_size.y / 2.0) * m_camera.scale;
                    for (unsigned int x = 0; x < m_size.x; ++x) {
                        double re = m_camera.centerX + (static_cast<double>(x) - m_size.x / 2.0) * m_camera.scale;
                        sf::Color color = computePixel(re, im);
                        m_image.setPixel({x, y}, color);
                    }
                }
            });
        }

        for (auto& worker : workers) worker.join();
        m_texture.update(m_image);
        m_needsUpdate = false;
    }

    bool saveToFile(const std::filesystem::path& filepath) const override {
        return m_image.saveToFile(filepath);
    }

    void handleEvent(const sf::Event& event) override {
        if (m_camera.handleEvent(event, m_size)) {
            m_needsUpdate = true;
        }
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Up) {
                m_maxIter += 50;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::Down && m_maxIter > 50) {
                m_maxIter -= 50;
                m_needsUpdate = true;
            }
        }
    }

    void reset() override {
        m_camera.reset();
        m_maxIter = 150;
        m_palette = PaletteSettings{};
        m_animatePalette = false;
        m_needsUpdate = true;
    }

    void drawGui() override {
        int iter = m_maxIter;
        if (ImGui::SliderInt("Max Iterations", &iter, 10, 2000)) {
            m_maxIter = iter;
            m_needsUpdate = true;
        }

        ImGui::SeparatorText("Camera Animation");
        ImGui::Checkbox("Auto Zoom In", &m_camera.autoZoom);
        if (m_camera.autoZoom) {
            ImGui::SliderFloat("Zoom Speed", &m_camera.zoomSpeed, 0.05f, 2.0f, "%.2f");
        }

        if (ImGui::Button("Reset View & Params")) {
            reset();
        }
    }

protected:
    void drawPaletteSelectorGui(bool allowFrequency = false) {
        ImGui::SeparatorText("Color Palette");
        const char* paletteNames[] = {
            "Classic", "Fire", "Spider", "Ocean", "Inferno", "Custom"
        };
        int currentPalette = static_cast<int>(m_palette.type);
        if (ImGui::Combo("Palette", &currentPalette, paletteNames, IM_ARRAYSIZE(paletteNames))) {
            m_palette.type = static_cast<PaletteType>(currentPalette);
            m_needsUpdate = true;
        }

        if (m_palette.type == PaletteType::Classic) {
            bool changed = false;
            changed |= ImGui::SliderScalar("Red coeff",   ImGuiDataType_Double, &m_palette.redCoeff,   &m_coeffMin, &m_coeffMax, "%.2f");
            changed |= ImGui::SliderScalar("Green coeff", ImGuiDataType_Double, &m_palette.greenCoeff, &m_coeffMin, &m_coeffMax, "%.2f");
            changed |= ImGui::SliderScalar("Blue coeff",  ImGuiDataType_Double, &m_palette.blueCoeff,  &m_coeffMin, &m_coeffMax, "%.2f");
            if (changed) m_needsUpdate = true;
        } else if (m_palette.type == PaletteType::Custom) {
            float aRgb[3] = {m_palette.customA.r / 255.f, m_palette.customA.g / 255.f, m_palette.customA.b / 255.f};
            float bRgb[3] = {m_palette.customB.r / 255.f, m_palette.customB.g / 255.f, m_palette.customB.b / 255.f};
            if (ImGui::ColorEdit3("Color A", aRgb)) {
                m_palette.customA = sf::Color(
                    static_cast<std::uint8_t>(aRgb[0] * 255.f),
                    static_cast<std::uint8_t>(aRgb[1] * 255.f),
                    static_cast<std::uint8_t>(aRgb[2] * 255.f)
                );
                m_needsUpdate = true;
            }
            if (ImGui::ColorEdit3("Color B", bRgb)) {
                m_palette.customB = sf::Color(
                    static_cast<std::uint8_t>(bRgb[0] * 255.f),
                    static_cast<std::uint8_t>(bRgb[1] * 255.f),
                    static_cast<std::uint8_t>(bRgb[2] * 255.f)
                );
                m_needsUpdate = true;
            }
        }

        if (allowFrequency) {
            if (ImGui::SliderScalar("Frequency", ImGuiDataType_Double, &m_palette.frequency, &m_freqMin, &m_freqMax, "%.4f")) {
                m_needsUpdate = true;
            }
        }

        drawPaletteAnimationGui();
    }

    virtual sf::Color computePixel(double re, double im) const = 0;

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        target.draw(m_sprite, states);
    }

    Camera m_camera;
    int m_maxIter = 150;
    PaletteSettings m_palette;

private:
    static constexpr double m_coeffMin = 0.0;
    static constexpr double m_coeffMax = 30.0;
    static constexpr double m_freqMin  = 0.001;
    static constexpr double m_freqMax  = 0.2;

    sf::Image m_image;
    sf::Texture m_texture;
    sf::Sprite m_sprite;
};