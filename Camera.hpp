#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>

class Camera {
public:
    bool handleEvent(const sf::Event& event, sf::Vector2u windowSize) {
        bool changed = false;

        if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                double mouseReBefore = centerX + (wheel->position.x - windowSize.x / 2.0) * scale;
                double mouseImBefore = centerY + (wheel->position.y - windowSize.y / 2.0) * scale;
                double zoomFactor = (wheel->delta > 0) ? 0.8 : 1.25;
                scale *= zoomFactor;
                centerX = mouseReBefore - (wheel->position.x - windowSize.x / 2.0) * scale;
                centerY = mouseImBefore - (wheel->position.y - windowSize.y / 2.0) * scale;
                changed = true;
            }
        }
        else if (const auto* btn = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging = true;
                lastMousePos = btn->position;
            }
        }
        else if (const auto* btn = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging = false;
            }
        }
        else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
            if (isDragging) {
                sf::Vector2i delta = move->position - lastMousePos;
                centerX -= delta.x * scale;
                centerY -= delta.y * scale;
                lastMousePos = move->position;
                changed = true;
            }
        }
        return changed;
    }

    bool update(float dt) {
        if (!autoZoom) return false;
        // Плавное приближение к точке (centerX, centerY)
        double factor = std::exp(-static_cast<double>(zoomSpeed) * static_cast<double>(dt));
        scale *= factor;
        if (scale < 1e-14) scale = 1e-14;
        return true;
    }

    void reset() {
        centerX = 0.0;
        centerY = 0.0;
        scale = 1.0;
        autoZoom = false;
    }

    double centerX = 0.0;
    double centerY = 0.0;
    double scale = 1.0;
    bool autoZoom = false;
    float zoomSpeed = 0.45f;

private:
    bool isDragging = false;
    sf::Vector2i lastMousePos{0, 0};
};