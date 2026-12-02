#include "Mandelbrot.hpp"
#include "Newton.hpp"
#include "SierpinskiCarpet.hpp"
#include "Julia.hpp"

#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>

#include <memory>
#include <optional>
#include <vector>

int main() {
    constexpr sf::Vector2u windowSize{1900, 1080};
    sf::RenderWindow window(sf::VideoMode(windowSize), "Fractal Explorer - SFML 3.1.0");
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }

    ImGui::GetIO().Fonts->AddFontDefault();

    std::vector<std::unique_ptr<Fractal>> fractals;
    fractals.reserve(4);
    fractals.push_back(std::make_unique<Mandelbrot>(windowSize));
    fractals.push_back(std::make_unique<Newton>(windowSize));
    fractals.push_back(std::make_unique<SierpinskiCarpet>(windowSize));
    fractals.push_back(std::make_unique<Julia>(windowSize));

    std::size_t activeIdx = 0;
    sf::Clock deltaClock;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            ImGuiIO& io = ImGui::GetIO();

            // Горячие клавиши работают, если пользователь не вводит текст в поля ImGui
            if (!io.WantTextInput) {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::Num1) {
                        activeIdx = 0;
                    } else if (key->code == sf::Keyboard::Key::Num2) {
                        activeIdx = 1;
                    } else if (key->code == sf::Keyboard::Key::Num3) {
                        activeIdx = 2;
                    } else if (key->code == sf::Keyboard::Key::Num4) {
                        activeIdx = 3;
                    } else if (key->code == sf::Keyboard::Key::R) {
                        fractals[activeIdx]->reset();
                    }
                }
            }

            // Не передаём события мыши фракталу, если курсор находится над окном ImGui
            const bool isMouseEvent = event->is<sf::Event::MouseWheelScrolled>() ||
                                    event->is<sf::Event::MouseButtonPressed>() ||
                                    event->is<sf::Event::MouseButtonReleased>() ||
                                    event->is<sf::Event::MouseMoved>();

            if (!(isMouseEvent && io.WantCaptureMouse)) {
                fractals[activeIdx]->handleEvent(*event);
            }
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        // Панель управления параметрами активного фрактала
        ImGui::Begin("Fractal Settings");

        const char* items[] = {
            "Mandelbrot",
            "Newton",
            "Sierpinski Carpet",
            "Julia"
        };
        int currentItem = static_cast<int>(activeIdx);
        if (ImGui::Combo("Fractal", &currentItem, items, IM_ARRAYSIZE(items))) {
            activeIdx = static_cast<std::size_t>(currentItem);
        }

        ImGui::Separator();
        fractals[activeIdx]->drawGui();

        ImGui::End();

        // Пересчёт текстуры/вершин только если m_needsUpdate == true
        fractals[activeIdx]->generate();

        window.setTitle(fractals[activeIdx]->getName() +
                       " | [1-4] Switch | [R] Reset | [Up/Down] Detail | [Wheel] Zoom");
        window.clear(sf::Color(15, 15, 22));
        window.draw(*fractals[activeIdx]);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}