#include "SmoothAnimation.h"
#include "../AnimationRegistry.h"

namespace {
// Hash the position rather than the frame. LEDs sharing a junction sparkle
// together, and each point keeps its timing across changes in frame rate.
uint32_t scatter(uint32_t value)
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    return value ^ (value >> 16);
}

class SunlitTwinkleAnimation : public SmoothAnimation
{
public:
    explicit SunlitTwinkleAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::SUNLIGHT) {}

    const char *getName() const override { return "Sunlit Twinkle"; }
    bool inPlaylist(Holiday list) const override
    {
        return list == Holiday::None || list == Holiday::Christmas;
    }

    Flow::Color sample(float x, float y, float t) const override
    {
        const uint32_t col = uint32_t(std::round((x + 1) * 1024));
        const uint32_t row = uint32_t(std::round((y + 1) * 1024));
        const uint32_t seed = scatter((row << 12) | col);
        const float period = 4.5f + (seed >> 16) * (5.0f / 65536);
        const float cycle = t / period + (seed & 0xffff) / 65536.0f;
        const float turn = std::floor(cycle);
        const float age = (cycle - turn) * period;

        // Vary the color and tail on each return. Scale controls the
        // overlap of the twinkles without moving their points of origin.
        const uint32_t spark = scatter(seed + uint32_t(turn));
        const float attack = 0.32f + (spark & 255) * 0.0007f;
        const float tail = (0.55f + ((spark >> 8) & 255) * 0.002f) * scale;
        if (age >= attack + tail) return {0, 0, 0};
        const float light = Flow::smoothstep(age < attack ? age / attack :
                                             1 - (age - attack) / tail);
        const float hue = (spark >> 16) / 65536.0f;
        const Flow::Color color = Flow::mix(colorAt(0), colorAt(hue), Flow::smoothstep(light * 1.6f));
        return Flow::multiply(color, light * (0.65f + 0.35f * light));
    }
};
REGISTER_ANIMATION(SunlitTwinkleAnimation)
} // namespace
