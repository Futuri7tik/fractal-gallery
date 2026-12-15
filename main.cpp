#include "Mandelbrot.hpp"
#include "Newton.hpp"
#include "SierpinskiCarpet.hpp"
#include "SierpinskiTriangle.hpp"
#include "PythagorasTree.hpp"
#include "Julia.hpp"
#include "Phoenix.hpp"
#include "Spider.hpp"
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::filesystem::path makeScreenshotPath(std::size_t idx) {
    namespace fs = std::filesystem;
    fs::create_directories("screenshots");

    const auto now = std::chrono::system_clock::now();
    const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    const std::string filename = "fractal_" + std::to_string(idx) + "_" + std::to_string(secs) + ".png";
    return fs::path("screenshots") / filename;
}

} // namespace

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
    fractals.reserve(8);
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
    std::string statusMessage;
    float statusTimer = 0.0f;

    auto triggerSave = [&]() {
        fractals[activeIdx]->generate();
        const auto outPath = makeScreenshotPath(activeIdx);
        if (fractals[activeIdx]->saveToFile(outPath)) {
            statusMessage = "Saved: " + outPath.string();
        } else {
            statusMessage = "Failed to save: " + outPath.string();
        }
        statusTimer = 4.0f;
    };

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (!io.WantTextInput) {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    if (key->code == sf::Keyboard::Key::R) {
                        fractals[activeIdx]->reset();
                    } else if (key->code == sf::Keyboard::Key::F12) {
                        triggerSave();
                    }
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

        const float dt = deltaClock.restart().asSeconds();
        if (statusTimer > 0.0f) {
            statusTimer -= dt;
            if (statusTimer <= 0.0f) {
                statusMessage.clear();
            }
        }

        fractals[activeIdx]->update(dt);

        ImGui::SFML::Update(window, sf::seconds(dt));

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

        ImGui::SeparatorText("Export");
        if (ImGui::Button("Save PNG [F12]")) {
            triggerSave();
        }
        if (!statusMessage.empty()) {
            ImGui::TextWrapped("%s", statusMessage.c_str());
        }

        ImGui::Separator();
        fractals[activeIdx]->drawGui();
        ImGui::End();

        fractals[activeIdx]->generate();

        window.setTitle(fractals[activeIdx]->getName() +
            " | [R] Reset | [F12] Save | [Wheel] Zoom | [Drag] Pan");
        window.clear(sf::Color(15, 15, 22));
        window.draw(*fractals[activeIdx]);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}