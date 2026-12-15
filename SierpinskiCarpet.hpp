#pragma once
#include "Fractal.hpp"
#include "Camera.hpp"
#include <imgui.h>
#include <algorithm>
#include <cstdint>

class SierpinskiCarpet : public Fractal {
public:
    explicit SierpinskiCarpet(sf::Vector2u size) : Fractal(size) {
        SierpinskiCarpet::reset();
    }

    void reset() override {
        m_depth = 5;
        m_animateDepth = false;
        m_animTimer = 0.0f;
        m_camera.reset();
        m_camera.scale = 1.0;
        m_carpetColor = sf::Color(40, 180, 220);
        m_holeColor = sf::Color(15, 15, 22);
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Sierpinski Carpet (Depth: " + std::to_string(m_depth) + ")";
    }

    void update(float dt) override {
        if (m_camera.update(dt)) {
            m_needsUpdate = true;
        }
        if (m_animateDepth) {
            m_animTimer += dt;
            if (m_animTimer >= m_animInterval) {
                m_animTimer = 0.0f;
                m_depth = (m_depth >= 7) ? 1 : m_depth + 1;
                m_needsUpdate = true;
            }
        }
    }

    bool saveToFile(const std::filesystem::path& filepath) const override {
        sf::RenderTexture rt(m_size);
        rt.clear(sf::Color(15, 15, 22));
        sf::RenderStates states;
        states.transform = getViewTransform();
        rt.draw(m_vertices, states);
        rt.display();
        return rt.getTexture().copyToImage().saveToFile(filepath);
    }

    void drawGui() override {
        ImGui::SeparatorText("Carpet Parameters");

        int depth = m_depth;
        if (ImGui::SliderInt("Recursion Depth", &depth, 1, 7)) {
            m_depth = depth;
            m_needsUpdate = true;
        }

        ImGui::Checkbox("Animate Depth", &m_animateDepth);
        if (m_animateDepth) {
            ImGui::SliderFloat("Step Interval (s)", &m_animInterval, 0.2f, 2.5f, "%.2f");
        }

        ImGui::SeparatorText("Color Palette");
        float carpetRgb[3] = {
            m_carpetColor.r / 255.f,
            m_carpetColor.g / 255.f,
            m_carpetColor.b / 255.f
        };
        float holeRgb[3] = {
            m_holeColor.r / 255.f,
            m_holeColor.g / 255.f,
            m_holeColor.b / 255.f
        };

        bool colorChanged = false;
        if (ImGui::ColorEdit3("Carpet Color", carpetRgb)) {
            m_carpetColor.r = static_cast<std::uint8_t>(carpetRgb[0] * 255.f);
            m_carpetColor.g = static_cast<std::uint8_t>(carpetRgb[1] * 255.f);
            m_carpetColor.b = static_cast<std::uint8_t>(carpetRgb[2] * 255.f);
            colorChanged = true;
        }
        if (ImGui::ColorEdit3("Hole Color", holeRgb)) {
            m_holeColor.r = static_cast<std::uint8_t>(holeRgb[0] * 255.f);
            m_holeColor.g = static_cast<std::uint8_t>(holeRgb[1] * 255.f);
            m_holeColor.b = static_cast<std::uint8_t>(holeRgb[2] * 255.f);
            colorChanged = true;
        }

        if (colorChanged) {
            m_needsUpdate = true;
        }

        if (ImGui::Button("Reset View & Params")) {
            reset();
        }
    }

    void handleEvent(const sf::Event& event) override {
        if (m_camera.handleEvent(event, m_size)) {
            m_needsUpdate = true;
        }
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Up && m_depth < 7) {
                ++m_depth;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::Down && m_depth > 1) {
                --m_depth;
                m_needsUpdate = true;
            }
        }
    }

    void generate() override {
        if (!m_needsUpdate) return;
        m_vertices.clear();

        float side = static_cast<float>(std::min(m_size.x, m_size.y)) * 0.85f;
        float startX = (m_size.x - side) / 2.f;
        float startY = (m_size.y - side) / 2.f;

        addQuad(startX, startY, side, m_carpetColor);
        subdivide(startX, startY, side, m_depth);
        m_needsUpdate = false;
    }

protected:
    sf::Transform getViewTransform() const {
        float zoom = static_cast<float>(1.0 / m_camera.scale);
        float cx = m_size.x * 0.5f;
        float cy = m_size.y * 0.5f;

        sf::Transform transform;
        transform.translate({cx, cy});
        transform.scale({zoom, zoom});
        transform.translate({
            -cx - static_cast<float>(m_camera.centerX),
            -cy - static_cast<float>(m_camera.centerY)
        });
        return transform;
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        states.transform = getViewTransform();
        target.draw(m_vertices, states);
    }

private:
    void subdivide(float x, float y, float size, int depth) {
        if (depth == 0) return;
        float subSize = size / 3.f;
        addQuad(x + subSize, y + subSize, subSize, m_holeColor);

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (row == 1 && col == 1) continue;
                subdivide(x + col * subSize, y + row * subSize, subSize, depth - 1);
            }
        }
    }

    void addQuad(float x, float y, float size, sf::Color color) {
        sf::Vertex v0{{x, y}, color};
        sf::Vertex v1{{x + size, y}, color};
        sf::Vertex v2{{x + size, y + size}, color};
        sf::Vertex v3{{x, y + size}, color};

        m_vertices.append(v0);
        m_vertices.append(v1);
        m_vertices.append(v2);
        m_vertices.append(v0);
        m_vertices.append(v2);
        m_vertices.append(v3);
    }

    sf::VertexArray m_vertices{sf::PrimitiveType::Triangles};
    int m_depth = 5;
    bool m_animateDepth = false;
    float m_animInterval = 0.8f;
    float m_animTimer = 0.0f;
    sf::Color m_carpetColor{40, 180, 220};
    sf::Color m_holeColor{15, 15, 22};
    Camera m_camera;
};