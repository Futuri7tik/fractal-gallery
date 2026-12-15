#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

enum class PaletteType : int {
    Classic = 0,
    Fire,
    Spider,
    Ocean,
    Inferno,
    Custom
};

struct PaletteSettings {
    PaletteType type = PaletteType::Classic;
    double redCoeff = 9.0;
    double greenCoeff = 15.0;
    double blueCoeff = 8.5;
    double frequency = 0.02;
    double phase = 0.0; // Сдвиг фазы (в радианах или долях цикла)
    sf::Color customA{0, 0, 200, 255};
    sf::Color customB{255, 255, 200, 255};
};

namespace FractalPalette {

inline sf::Color lerpColor(sf::Color a, sf::Color b, double t) {
    t = std::clamp(t, 0.0, 1.0);
    return sf::Color(
        static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
        255
    );
}

// t в диапазоне [0.0, 1.0]
inline sf::Color sample(double t, const PaletteSettings& p) {
    double u = t + p.phase;
    u = u - std::floor(u);
    if (u < 0.0) u += 1.0;

    switch (p.type) {
        case PaletteType::Classic: {
            auto r = static_cast<std::uint8_t>(std::clamp(p.redCoeff   * (1.0 - u) * u * u * u * 255.0, 0.0, 255.0));
            auto g = static_cast<std::uint8_t>(std::clamp(p.greenCoeff * (1.0 - u) * (1.0 - u) * u * u * 255.0, 0.0, 255.0));
            auto b = static_cast<std::uint8_t>(std::clamp(p.blueCoeff  * (1.0 - u) * (1.0 - u) * (1.0 - u) * u * 255.0, 0.0, 255.0));
            return sf::Color(r, g, b, 255);
        }
        case PaletteType::Fire: {
            double r = 255.0 * std::min(1.0, u * 3.0);
            double g = 255.0 * std::min(1.0, std::max(0.0, u * 3.0 - 1.0));
            double b = 255.0 * std::min(1.0, std::max(0.0, u * 3.0 - 2.0));
            return sf::Color(
                static_cast<std::uint8_t>(r),
                static_cast<std::uint8_t>(g),
                static_cast<std::uint8_t>(b),
                255
            );
        }
        case PaletteType::Spider: {
            double r = 255.0 * std::min(1.0, std::max(0.0, 3.0 * u - 1.0));
            double g = 255.0 * std::min(1.0, std::max(0.0, 1.0 - std::abs(2.0 * u - 1.0)));
            double b = 255.0 * std::min(1.0, std::max(0.0, 1.0 - 3.0 * u));
            return sf::Color(
                static_cast<std::uint8_t>(r),
                static_cast<std::uint8_t>(g),
                static_cast<std::uint8_t>(b),
                255
            );
        }
        case PaletteType::Ocean: {
            constexpr double twoPi = 6.28318530717958647692;
            double r = 127.5 + 127.5 * std::cos(twoPi * (u + 0.0));
            double g = 127.5 + 127.5 * std::cos(twoPi * (u + 0.15));
            double b = 127.5 + 127.5 * std::sin(twoPi * (u + 0.25));
            return sf::Color(
                static_cast<std::uint8_t>(std::clamp(r * 0.45, 0.0, 255.0)),
                static_cast<std::uint8_t>(std::clamp(g * 0.85, 0.0, 255.0)),
                static_cast<std::uint8_t>(std::clamp(b, 0.0, 255.0)),
                255
            );
        }
        case PaletteType::Inferno: {
            constexpr double twoPi = 6.28318530717958647692;
            double r = 0.5 + 0.5 * std::cos(twoPi * (1.0 * u + 0.00));
            double g = 0.5 + 0.5 * std::cos(twoPi * (1.0 * u + 0.15));
            double b = 0.5 + 0.5 * std::cos(twoPi * (1.0 * u + 0.20));
            return sf::Color(
                static_cast<std::uint8_t>(std::clamp(r * 255.0, 0.0, 255.0)),
                static_cast<std::uint8_t>(std::clamp(g * 220.0, 0.0, 255.0)),
                static_cast<std::uint8_t>(std::clamp(b * 180.0, 0.0, 255.0)),
                255
            );
        }
        case PaletteType::Custom:
        default: {
            double wave = 0.5 - 0.5 * std::cos(6.28318530717958647692 * u);
            return lerpColor(p.customA, p.customB, wave);
        }
    }
}

} // namespace FractalPalette