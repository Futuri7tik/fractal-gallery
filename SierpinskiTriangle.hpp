#pragma once
#include "Fractal.hpp"
#include "Camera.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

class SierpinskiTriangle : public Fractal {
public:
    explicit SierpinskiTriangle(sf::Vector2u size) : Fractal(size) {
        SierpinskiTriangle::reset();
    }

    void reset() override {
        m_depth = 6;
        m_animateDepth = false;
        m_animTimer = 0.0f;
        m_camera.reset();
        m_needsUpdate = true;
        m_camera.scale = 1.0;
    }

    std::string getName() const override {
        return "Sierpinski Triangle (Depth: " + std::to_string(m_depth) + ")";
    }

    void update(float dt) override {
        if (m_camera.update(dt)) {
            m_needsUpdate = true;
        }
        if (m_animateDepth) {
            m_animTimer += dt;
            if (m_animTimer >= m_animInterval) {
                m_animTimer = 0.0f;
                m_depth = (m_depth >= 10) ? 1 : m_depth + 1;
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

    void handleEvent(const sf::Event& event) override {
        if (m_camera.handleEvent(event, m_size)) {
            m_needsUpdate = true;
        }
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Up && m_depth < 9) {
                ++m_depth;
                m_needsUpdate = true;
            } else if (key->code == sf::Keyboard::Key::Down && m_depth > 1) {
                --m_depth;
                m_needsUpdate = true;
            }
        }
    }

    void drawGui() override {
        int depth = m_depth;
        if (ImGui::SliderInt("Recursion Depth", &depth, 1, 13)) {
            m_depth = depth;
            m_needsUpdate = true;
        }

        ImGui::Checkbox("Animate Depth", &m_animateDepth);
        if (m_animateDepth) {
            ImGui::SliderFloat("Step Interval (s)", &m_animInterval, 0.2f, 2.5f, "%.2f");
        }

        bool colorChanged = false;
        float baseRgb[3] = {
            m_color.r / 255.f,
            m_color.g / 255.f,
            m_color.b / 255.f
        };
        if (ImGui::ColorEdit3("Base Color", baseRgb)) {
            m_color.r = static_cast<std::uint8_t>(baseRgb[0] * 255.f);
            m_color.g = static_cast<std::uint8_t>(baseRgb[1] * 255.f);
            m_color.b = static_cast<std::uint8_t>(baseRgb[2] * 255.f);
            colorChanged = true;
        }

        if (colorChanged) {
            m_needsUpdate = true;
        }

        if (ImGui::Button("Reset View & Params")) {
            reset();
        }
    }

    void generate() override {
        if (!m_needsUpdate) return;
        m_vertices.clear();

        float side = static_cast<float>(std::min(m_size.x, m_size.y)) * 0.85f;
        float height = side * std::sqrt(3.0f) / 2.0f;

        float cx = m_size.x / 2.0f;
        float bottomY = m_size.y * 0.9f;

        sf::Vector2f p0{cx, bottomY - height};
        sf::Vector2f p1{cx - side / 2.0f, bottomY};
        sf::Vector2f p2{cx + side / 2.0f, bottomY};

        addTriangle(p0, p1, p2, m_color);
        subdivide(p0, p1, p2, m_depth);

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
    sf::Color m_color{0, 0, 200};

    void subdivide(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, int depth) {
        if (depth == 0) return;

        sf::Vector2f ab = {(a.x + b.x) / 2.0f, (a.y + b.y) / 2.0f};
        sf::Vector2f bc = {(b.x + c.x) / 2.0f, (b.y + c.y) / 2.0f};
        sf::Vector2f ca = {(c.x + a.x) / 2.0f, (c.y + a.y) / 2.0f};

        addTriangle(ab, bc, ca, sf::Color(15, 15, 22));

        subdivide(a, ab, ca, depth - 1);
        subdivide(ab, b, bc, depth - 1);
        subdivide(ca, bc, c, depth - 1);
    }

    void addTriangle(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color color) {
        sf::Vertex v;
        v.position = a;
        v.color = color;
        m_vertices.append(v);

        v.position = b;
        m_vertices.append(v);

        v.position = c;
        m_vertices.append(v);
    }

    sf::VertexArray m_vertices{sf::PrimitiveType::Triangles};
    int m_depth = 6;
    bool m_animateDepth = false;
    float m_animInterval = 0.8f;
    float m_animTimer = 0.0f;
    Camera m_camera;
};