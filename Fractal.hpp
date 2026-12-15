#pragma once
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <filesystem>
#include <string>

class Fractal : public sf::Drawable {
public:
    explicit Fractal(sf::Vector2u windowSize) : m_size(windowSize) {}
    virtual ~Fractal() = default;

    virtual void generate() = 0;
    virtual void update(float dt) { (void)dt; }
    virtual void handleEvent(const sf::Event& event) {}
    virtual void reset() = 0;
    virtual std::string getName() const = 0;
    virtual bool saveToFile(const std::filesystem::path& filepath) const = 0;

    // Отрисовка виджетов ImGui для конкретного фрактала
    virtual void drawGui() {}

protected:
    sf::Vector2u m_size;
    bool m_needsUpdate = true;
    bool m_animatePalette = false;
    float m_paletteSpeed = 0.15f;

    void markDirty() { m_needsUpdate = true; }

    void stepPaletteAnimation(float dt, double& phase) {
        if (m_animatePalette) {
            phase += static_cast<double>(m_paletteSpeed) * static_cast<double>(dt);
            phase = phase - std::floor(phase);
            if (phase < 0.0) phase += 1.0;
            m_needsUpdate = true;
        }
    }

    void drawPaletteAnimationGui() {
        ImGui::SeparatorText("Palette Animation");
        ImGui::Checkbox("Cycle Palette", &m_animatePalette);
        if (m_animatePalette) {
            ImGui::SliderFloat("Palette Speed", &m_paletteSpeed, -1.0f, 1.0f, "%.2f");
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override = 0;
};