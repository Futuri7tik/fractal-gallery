#include "Mandelbrot.hpp"
#include "Newton.hpp"
#include "SierpinskiCarpet.hpp"
#include "SierpinskiTriangle.hpp"
#include "PythagorasTree.hpp"
#include "Julia.hpp"
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <memory>
#include <optional>
#include <vector>
#include "Phoenix.hpp"
#include "Spider.hpp"

int main() {
    constexpr sf::Vector2u windowSize{1900, 1080};
    sf::RenderWindow window(sf::VideoMode(windowSize), "Fractal Explorer - SFML 3.1.0");
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    io.Fonts->AddFontDefault();

    std::vector<std::unique_ptr<Fractal>> fractals;
    fractals.reserve(6);
    fractals.push_back(std::make_unique<Mandelbrot>(windowSize));
    fractals.push_back(std::make_unique<Newton>(windowSize));
    fractals.push_back(std::make_unique<Julia>(windowSize));
    fractals.push_back(std::make_unique<SierpinskiCarpet>(windowSize));
    fractals.push_back(std::make_unique<SierpinskiTriangle>(windowSize));
    fractals.push_back(std::make_unique<PythagorasTree>(windowSize));
    fractals.push_back(std::make_unique<Phoenix>(windowSize));
    fractals.push_back(std::make_unique<Spider>(windowSize));

    std::size_t activeIdx = 0;
    sf::Clock deltaClock;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (!io.WantTextInput) {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::R) fractals[activeIdx]->reset();
                }
            }

            const bool isMouseEvent = event->is<sf::Event::MouseWheelScrolled>() ||
                                      event->is<sf::Event::MouseButtonPressed>() ||
                                      event->is<sf::Event::MouseButtonReleased>() ||
                                      event->is<sf::Event::MouseMoved>();
            if (!(isMouseEvent && io.WantCaptureMouse)) {
                fractals[activeIdx]->handleEvent(*event);
            }
        }

        ImGui::SFML::Update(window, deltaClock.restart());

        ImGui::Begin("Fractal Settings");
        const char* items[] = {
            "Mandelbrot",
            "Newton",
            "Julia",
            "Sierpinski Carpet",
            "Sierpinski Triangle",
            "Pythagoras Tree",
            "Phoenix",
            "Spider"
        };
        int currentItem = static_cast<int>(activeIdx);
        if (ImGui::Combo("Fractal", &currentItem, items, IM_ARRAYSIZE(items))) {
            activeIdx = static_cast<std::size_t>(currentItem);
        }
        ImGui::Separator();
        fractals[activeIdx]->drawGui();
        ImGui::End();

        fractals[activeIdx]->generate();

        window.setTitle(fractals[activeIdx]->getName() +
            " | [R] Reset | [Wheel] Zoom | [Drag] Pan");
        window.clear(sf::Color(15, 15, 22));
        window.draw(*fractals[activeIdx]);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}
