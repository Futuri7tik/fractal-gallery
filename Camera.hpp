#pragma once
#include <SFML/Graphics.hpp>

class Camera {
public:
    void handleEvent(const sf::Event& event, sf::Vector2u windowSize) {
        // Зум колесиком мыши
        if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                double mouseReBefore = centerX + (wheel->position.x - windowSize.x / 2.0) * scale;
                double mouseImBefore = centerY + (wheel->position.y - windowSize.y / 2.0) * scale;
                double zoomFactor = (wheel->delta > 0) ? 0.8 : 1.25;
                scale *= zoomFactor;
                centerX = mouseReBefore - (wheel->position.x - windowSize.x / 2.0) * scale;
                centerY = mouseImBefore - (wheel->position.y - windowSize.y / 2.0) * scale;
            }
        }
        // Начало перетаскивания (ЛКМ)
        else if (const auto* btn = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging = true;
                lastMousePos = btn->position;
            }
        }
        // Окончание перетаскивания
        else if (const auto* btn = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (btn->button == sf::Mouse::Button::Left) {
                isDragging = false;
            }
        }
        // Сдвиг камеры при движении мыши
        else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
            if (isDragging) {
                sf::Vector2i delta = move->position - lastMousePos;
                centerX -= delta.x * scale;
                centerY -= delta.y * scale;
                lastMousePos = move->position;
            }
        }
    }

    void reset() {
        centerX = 0.0;
        centerY = 0.0;
        scale = 1.0;
    }

    double centerX = 0.0;
    double centerY = 0.0;
    double scale = 1.0;

private:
    bool isDragging = false;
    sf::Vector2i lastMousePos{0, 0};
};