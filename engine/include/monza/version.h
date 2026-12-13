#pragma once
// Engine has no JUCE dependency. All internal signals are in volts.
namespace monza {
const char* engineVersion();
// Supply rails of the original (service manual): +12 V / -9 V.
constexpr float kRailPositive = 12.0f;
constexpr float kRailNegative = -9.0f;
}
