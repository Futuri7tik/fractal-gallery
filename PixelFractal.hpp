#pragma once
#include "Fractal.hpp"
#include "Camera.hpp"
#include <algorithm>
#include <cstdint>
#include <thread>
#include <vector>

class PixelFractal : public Fractal {
public:
    explicit PixelFractal(sf::Vector2u size)
        : Fractal(size),
          m_pixels(size.x * size.y * 4, 255),
          m_texture(size),
          m_sprite(m_texture) {
        m_camera.scale = 3.0 / size.x;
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
                        std::size_t idx = (static_cast<std::size_t>(y) * m_size.x + x) * 4;
                        m_pixels[idx]     = color.r;
                        m_pixels[idx + 1] = color.g;
                        m_pixels[idx + 2] = color.b;
                        m_pixels[idx + 3] = 255;
                    }
                }
            });
        }

        for (auto& worker : workers) worker.join();
        m_texture.update(m_pixels.data());
        m_needsUpdate = false;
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
        m_needsUpdate = true;
    }

    void drawGui() override {
        int iter = m_maxIter;
        if (ImGui::SliderInt("Max Iterations", &iter, 10, 2000)) {
            m_maxIter = iter;
            m_needsUpdate = true;
        }

        if (ImGui::Button("Reset View & Params")) {
            reset();
        }
    }

protected:
    virtual sf::Color computePixel(double re, double im) const = 0;

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        target.draw(m_sprite, states);
    }

    Camera m_camera;
    int m_maxIter = 150;

private:
    std::vector<std::uint8_t> m_pixels;
    sf::Texture m_texture;
    sf::Sprite m_sprite;
};