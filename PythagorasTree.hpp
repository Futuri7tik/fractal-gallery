#pragma once
#include "Fractal.hpp"
#include "Camera.hpp"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

class PythagorasTree : public Fractal {
public:
    explicit PythagorasTree(sf::Vector2u size) : Fractal(size) {
        PythagorasTree::reset();
    }

    void reset() override {
        m_depth = 10;
        m_angleDeg = 45.0f;
        m_camera.reset();
        m_camera.scale = 1.0;
        m_needsUpdate = true;
    }

    std::string getName() const override {
        return "Pythagoras Tree (Depth: " + std::to_string(m_depth) +
               ", Angle: " + std::to_string(static_cast<int>(m_angleDeg)) + "°)";
    }

    void handleEvent(const sf::Event& event) override {
        if (m_camera.handleEvent(event, m_size)) {
            m_needsUpdate = true;
        }
    }

    void drawGui() override {
        int depth = m_depth;
        if (ImGui::SliderInt("Recursion Depth", &depth, 1, 18)) {
            m_depth = depth;
            m_needsUpdate = true;
        }

        float angle = m_angleDeg;
        if (ImGui::SliderFloat("Branch Angle", &angle, 0.f, 90.f, "%.1f°")) {
            m_angleDeg = angle;
            m_needsUpdate = true;
        }

        if (ImGui::Button("Reset View & Params")) {
            reset();
        }

        ImGui::TextColored(ImVec4(1, 0.7f, 0.3f, 1),
            "Warning: depth > 12 may be slow");
    }

    void generate() override {
        if (!m_needsUpdate) return;
        m_vertices.clear();

        float baseSize = static_cast<float>(std::min(m_size.x, m_size.y)) * 0.16f;
        float startX = m_size.x * 0.5f - baseSize * 0.5f;
        float startY = m_size.y * 0.85f;

        buildTree(startX, startY, baseSize, 0.0f, m_depth);

        m_needsUpdate = false;
    }

protected:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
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

        states.transform = transform;
        target.draw(m_vertices, states);
    }

private:
    void buildTree(float x, float y, float size, float rotationRad, int depth) {
        if (depth <= 0 || size < 0.5f) return;

        float cosR = std::cos(rotationRad);
        float sinR = std::sin(rotationRad);

        // Локальные координаты квадрата: (0, 0) — левый нижний угол,
        // (size, 0) — правый нижний, (0, -size) — левый верхний в экранных координатах
        auto rotate = [&](float lx, float ly) -> sf::Vector2f {
            return {
                x + lx * cosR - ly * sinR,
                y + lx * sinR + ly * cosR
            };
        };

        sf::Vector2f bl = rotate(0.0f, 0.0f);
        sf::Vector2f br = rotate(size, 0.0f);
        sf::Vector2f tr = rotate(size, -size);
        sf::Vector2f tl = rotate(0.0f, -size);

        float maxD = static_cast<float>(std::max(1, m_depth));
        float t = 1.0f - static_cast<float>(depth) / maxD;
        sf::Color color = blendColors(
            sf::Color(45, 135, 55),
            sf::Color(130, 210, 75),
            t
        );

        addQuad(bl, br, tr, tl, color);

        // Единичный вектор вдоль верхнего ребра tl -> tr и перпендикуляр «наружу/вверх»
        float dx = tr.x - tl.x;
        float dy = tr.y - tl.y;
        float len = std::hypot(dx, dy);
        if (len < 1e-5f) return;

        float ux = dx / len;
        float uy = dy / len;
        float px = uy;
        float py = -ux;

        float alpha = m_angleDeg * M_PIf / 180.0f;
        float cosA = std::cos(alpha);
        float sinA = std::sin(alpha);

        // Вершина прямоугольного треугольника над верхним ребром квадрата
        float leftLen = size * cosA;
        float proj = leftLen * cosA;
        float height = leftLen * sinA;

        sf::Vector2f top{
            tl.x + ux * proj + px * height,
            tl.y + uy * proj + py * height
        };

        // Левая ветвь: основание от tl до top
        float leftAngle = std::atan2(top.y - tl.y, top.x - tl.x);
        buildTree(tl.x, tl.y, leftLen, leftAngle, depth - 1);

        // Правая ветвь: основание от top до tr
        float rightLen = size * sinA;
        float rightAngle = std::atan2(tr.y - top.y, tr.x - top.x);
        buildTree(top.x, top.y, rightLen, rightAngle, depth - 1);
    }

    void addQuad(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Vector2f d, sf::Color color) {
        sf::Vertex v;
        v.color = color;

        v.position = a;
        m_vertices.append(v);
        v.position = b;
        m_vertices.append(v);
        v.position = c;
        m_vertices.append(v);

        v.position = a;
        m_vertices.append(v);
        v.position = c;
        m_vertices.append(v);
        v.position = d;
        m_vertices.append(v);
    }

    sf::Color blendColors(sf::Color a, sf::Color b, float t) const {
        t = std::clamp(t, 0.0f, 1.0f);
        return sf::Color(
            static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
            static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
            static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
            255
        );
    }

    sf::VertexArray m_vertices{sf::PrimitiveType::Triangles};
    int m_depth = 10;
    float m_angleDeg = 45.0f;
    Camera m_camera;
};