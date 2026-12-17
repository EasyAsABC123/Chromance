#include "SmoothAnimation.h"
#include "../AnimationRegistry.h"

namespace {
// A soft stripe with a dark gap on either side.
float band(float phase)
{
    return Flow::smoothstep(1 - 3 * std::fabs(phase - std::round(phase)));
}

// Single ribbons need tighter edges than intersecting particle masks.
// This concentrates the fixed current budget on the moving shape.
float ribbonMask(float phase, float sharpness = 5.5f)
{
    return Flow::smoothstep(1 - sharpness * std::fabs(phase - std::round(phase)));
}

class RosePulseAnimation : public SmoothAnimation
{
public:
    explicit RosePulseAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::ROSE) {}
    const char *getName() const override { return "Rose Pulse"; }
    Holiday holiday() const override { return Holiday::Valentine; }

    Flow::Color sample(float x, float y, float t) const override
    {
        // Pinch the upper lobes and taper the lower tip of a pulsing heart.
        x *= scale;
        y = y * scale - 0.12f + 0.58f * std::sqrt(std::fabs(x));
        const float radius = std::sqrt(x * x + y * y);
        const float beat = std::sin(t * 3.2f) + 0.35f * std::sin(t * 6.4f);
        return Flow::multiply(colorAt(radius - t * 0.12f),
                              Flow::smoothstep(1 - std::fabs(radius - 0.63f - beat * 0.09f) * 6.0f));
    }
};
REGISTER_ANIMATION(RosePulseAnimation)

class LibertyWavesAnimation : public SmoothAnimation
{
public:
    explicit LibertyWavesAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::LIBERTY) {}
    const char *getName() const override { return "Liberty Waves"; }
    Holiday holiday() const override { return Holiday::Independence; }

    Flow::Color sample(float x, float y, float t) const override
    {
        const float stripe = (y + 0.10f * std::sin(x * 4 - t)) * scale * 1.8f - t * 0.18f;
        return Flow::multiply(colorAt(stripe / 3), ribbonMask(stripe));
    }
};
REGISTER_ANIMATION(LibertyWavesAnimation)

class GhostLightsAnimation : public SmoothAnimation
{
public:
    explicit GhostLightsAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::SPOOKY) {}
    const char *getName() const override { return "Ghost Lights"; }
    Holiday holiday() const override { return Holiday::Halloween; }

    Flow::Color sample(float x, float y, float t) const override
    {
        // Wisps sway independently as they climb.
        const float drift = x * scale + 0.16f * std::sin(4 * y + t);
        const float mist = band(drift * 1.6f) * band(y * scale * 0.8f + t * 0.22f + x);
        return Flow::multiply(colorAt(drift * 0.7f + t * 0.08f), mist);
    }
};
REGISTER_ANIMATION(GhostLightsAnimation)

class CandyCaneAnimation : public SmoothAnimation
{
public:
    explicit CandyCaneAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::HOLLY) {}
    const char *getName() const override { return "Candy Cane"; }
    Holiday holiday() const override { return Holiday::Christmas; }

    Flow::Color sample(float x, float y, float t) const override
    {
        const float ribbon = (x + y * 0.7f) * scale * 1.65f - t * 0.26f;
        return Flow::multiply(colorAt(ribbon / 6), ribbonMask(ribbon));
    }
};
REGISTER_ANIMATION(CandyCaneAnimation)

class MidnightSparksAnimation : public SmoothAnimation
{
public:
    explicit MidnightSparksAnimation(AnimationController &controller)
        : SmoothAnimation(controller, Flow::CHAMPAGNE) {}
    const char *getName() const override { return "Midnight Sparks"; }
    Holiday holiday() const override { return Holiday::NewYear; }

    Flow::Color sample(float x, float y, float t) const override
    {
        const float radius = std::sqrt(x * x + y * y);
        const float ring = radius * scale * 1.4f - t * 0.32f;
        const float glint = std::sin(18 * x + 13 * y + 3 * t);
        return Flow::multiply(colorAt(radius + t * 0.1f), ribbonMask(ring) * (0.22f + 0.78f * glint * glint));
    }
};
REGISTER_ANIMATION(MidnightSparksAnimation)

float radius(float x, float y)
{
    return std::sqrt(x * x + y * y);
}

float shimmer(float x, float y, float t)
{
    return 0.64f + 0.36f * std::sin(13 * x + 9 * y + 2.5f * t);
}

class SeasonalPattern : public SmoothAnimation
{
public:
    SeasonalPattern(AnimationController &controller, int palette, Holiday event, const char *name)
        : SmoothAnimation(controller, palette), event(event), name(name) {}
    const char *getName() const override { return name; }
    Holiday holiday() const override { return event; }

private:
    Holiday event;
    const char *name;
};

class LoveLettersAnimation : public SeasonalPattern
{
public:
    explicit LoveLettersAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::ROSE, Holiday::Valentine, "Love Letters") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = ribbonMask(1.6f * (y - std::fabs(x) * 0.6f) - t * 0.22f);
        return Flow::multiply(colorAt(x * 0.45f + t * 0.06f), light);
    }
};
REGISTER_ANIMATION(LoveLettersAnimation)

class TwinHeartsAnimation : public SeasonalPattern
{
public:
    explicit TwinHeartsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::ROSE, Holiday::Valentine, "Twin Hearts") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float dx = std::fabs(x) - 0.46f;
        const float dy = y + 0.48f * std::sqrt(std::fabs(dx));
        const float pulse = 0.36f + 0.10f * std::sin(t * 2.4f + x * 1.5f);
        const float light = Flow::smoothstep(1 - 5 * std::fabs(radius(dx, dy) - pulse));
        return Flow::multiply(colorAt(y * 0.35f - t * 0.08f), light);
    }
};
REGISTER_ANIMATION(TwinHeartsAnimation)

class RosePetalsAnimation : public SeasonalPattern
{
public:
    explicit RosePetalsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::ROSE, Holiday::Valentine, "Rose Petals") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        const float light = ribbonMask(1.3f * r + 0.26f * std::sin(5 * angle + t) - t * 0.15f);
        return Flow::multiply(colorAt(r + t * 0.09f), light);
    }
};
REGISTER_ANIMATION(RosePetalsAnimation)

class SilkRibbonsAnimation : public SeasonalPattern
{
public:
    explicit SilkRibbonsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::ROSE, Holiday::Valentine, "Silk Ribbons") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = ribbonMask(y * 1.7f + 0.52f * std::sin(4 * x + t));
        return Flow::multiply(colorAt(x - t * 0.1f), light);
    }
};
REGISTER_ANIMATION(SilkRibbonsAnimation)

class PatriotPinwheelAnimation : public SeasonalPattern
{
public:
    explicit PatriotPinwheelAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::LIBERTY, Holiday::Independence, "Patriot Pinwheel") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        const float light = ribbonMask(6 * angle / Flow::TAU + 0.48f * r - t * 0.21f);
        return Flow::multiply(colorAt(2 * angle / Flow::TAU + 0.16f * r - t * 0.07f), light);
    }
};
REGISTER_ANIMATION(PatriotPinwheelAnimation)

class RocketTrailsAnimation : public SeasonalPattern
{
public:
    explicit RocketTrailsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::LIBERTY, Holiday::Independence, "Rocket Trails") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(2 * x) * band(0.65f * y + 0.36f * t + 0.35f * std::sin(5 * x));
        return Flow::multiply(colorAt(0.66f * x), light);
    }
};
REGISTER_ANIMATION(RocketTrailsAnimation)

class StarSpanglesAnimation : public SeasonalPattern
{
public:
    explicit StarSpanglesAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::LIBERTY, Holiday::Independence, "Star Spangles") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(2.3f * x + y) * band(2.1f * y) * shimmer(x, y, t);
        return Flow::multiply(colorAt(x * 0.3f + y * 0.6f + t * 0.1f), light);
    }
};
REGISTER_ANIMATION(StarSpanglesAnimation)

class ParadeMarchAnimation : public SeasonalPattern
{
public:
    explicit ParadeMarchAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::LIBERTY, Holiday::Independence, "Parade March") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = ribbonMask(2 * x - t * 0.28f + 0.28f * std::cos(6 * y));
        return Flow::multiply(colorAt((2 * x - t * 0.28f) / 3), light);
    }
};
REGISTER_ANIMATION(ParadeMarchAnimation)

class SpiderWebAnimation : public SeasonalPattern
{
public:
    explicit SpiderWebAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::SPOOKY, Holiday::Halloween, "Spider Web") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        const float light = ribbonMask(1.8f * r + 0.13f * std::cos(8 * angle) - t * 0.12f);
        return Flow::multiply(colorAt(angle / Flow::TAU + t * 0.08f), light);
    }
};
REGISTER_ANIMATION(SpiderWebAnimation)

class WitchBrewAnimation : public SeasonalPattern
{
public:
    explicit WitchBrewAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::SPOOKY, Holiday::Halloween, "Witch Brew") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = ribbonMask(1.25f * y + t * 0.18f + 0.30f * std::sin(x * 6 + t)) * shimmer(x, y, t);
        return Flow::multiply(colorAt(y * 0.4f - t * 0.07f), light);
    }
};
REGISTER_ANIMATION(WitchBrewAnimation)

class BatWingsAnimation : public SeasonalPattern
{
public:
    explicit BatWingsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::SPOOKY, Holiday::Halloween, "Bat Wings") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = ribbonMask(1.5f * y - 0.48f * std::sin(4 * std::fabs(x) - 1.6f * t));
        return Flow::multiply(colorAt(std::fabs(x) * 0.5f + t * 0.04f), light);
    }
};
REGISTER_ANIMATION(BatWingsAnimation)

class HauntedVortexAnimation : public SeasonalPattern
{
public:
    explicit HauntedVortexAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::SPOOKY, Holiday::Halloween, "Haunted Vortex") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        const float light = ribbonMask(3 * angle / Flow::TAU - 1.45f * r + 0.21f * t);
        return Flow::multiply(colorAt(r * 0.65f - t * 0.12f), light);
    }
};
REGISTER_ANIMATION(HauntedVortexAnimation)

class SnowfallAnimation : public SeasonalPattern
{
public:
    explicit SnowfallAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::CHAMPAGNE, Holiday::Christmas, "Snowfall") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(x * 2.4f + 0.14f * std::sin(t + y * 3)) * band(y * 1.7f - t * 0.38f + std::sin(x * 5));
        return Flow::multiply(colorAt(0.54f + 0.065f * std::sin(x * 4 + t)), light);
    }
};
REGISTER_ANIMATION(SnowfallAnimation)

class TreeLightsAnimation : public SeasonalPattern
{
public:
    explicit TreeLightsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::HOLLY, Holiday::Christmas, "Tree Lights") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(2.2f * x + y) * band(2.1f * y + 0.2f * std::sin(5 * x)) * shimmer(x, y, t);
        return Flow::multiply(colorAt(x + y + t * 0.08f), light);
    }
};
REGISTER_ANIMATION(TreeLightsAnimation)

class HearthGlowAnimation : public SeasonalPattern
{
public:
    explicit HearthGlowAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::HOLLY, Holiday::Christmas, "Hearth Glow") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = Flow::smoothstep(1.6f * y + 0.18f + 0.28f * std::sin(x * 9 + t * 2)) * shimmer(x, y, t);
        return Flow::multiply(colorAt(0.18f + 0.11f * std::sin(6 * y + 1.7f * t + x * 3)), light);
    }
};
REGISTER_ANIMATION(HearthGlowAnimation)

class ChristmasStarAnimation : public SeasonalPattern
{
public:
    explicit ChristmasStarAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::HOLLY, Holiday::Christmas, "Christmas Star") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        const float tip = 0.65f + 0.23f * std::cos(6 * angle + 0.45f * t);
        const float light = Flow::smoothstep(1 - 5 * std::fabs(r - tip));
        return Flow::multiply(colorAt(r * 0.7f + t * 0.05f), light);
    }
};
REGISTER_ANIMATION(ChristmasStarAnimation)

class ConfettiRainAnimation : public SeasonalPattern
{
public:
    explicit ConfettiRainAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::CHAMPAGNE, Holiday::NewYear, "Confetti Rain") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(2.4f * x + 0.3f * std::sin(4 * y + t)) * band(2 * y - t * 0.42f + x);
        return Flow::multiply(colorAt(x + y * 0.5f + t * 0.18f), light);
    }
};
REGISTER_ANIMATION(ConfettiRainAnimation)

class ChampagneFizzAnimation : public SeasonalPattern
{
public:
    explicit ChampagneFizzAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::CHAMPAGNE, Holiday::NewYear, "Champagne Fizz") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(2 * x + 0.18f * std::cos(5 * y - t)) * band(1.45f * y + t * 0.34f + std::sin(4 * x));
        return Flow::multiply(colorAt(0.22f + 0.14f * std::cos(x * 4 + t)), light);
    }
};
REGISTER_ANIMATION(ChampagneFizzAnimation)

class ClockHandsAnimation : public SeasonalPattern
{
public:
    explicit ClockHandsAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::CHAMPAGNE, Holiday::NewYear, "Clock Hands") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float r = radius(x, y);
        const float angle = std::atan2(y, x);
        // The web preview mirrors X. Sweep clockwise from twelve, with a
        // shorter hour hand and a silver minute hand that catches up to it.
        const float turn = angle / Flow::TAU + 0.25f;
        const float minute = ribbonMask(turn + 0.10f * t, 10);
        const float hour = ribbonMask(turn + t / 120 - 0.25f, 9) *
                           Flow::smoothstep((0.75f - r) * 5);
        return Flow::multiply(colorAt(0.12f + 0.41f * minute),
                              Flow::clamp01(hour + minute));
    }
};
REGISTER_ANIMATION(ClockHandsAnimation)

class DiscoBallAnimation : public SeasonalPattern
{
public:
    explicit DiscoBallAnimation(AnimationController &controller)
        : SeasonalPattern(controller, Flow::CHAMPAGNE, Holiday::NewYear, "Disco Ball") {}

    Flow::Color sample(float x, float y, float t) const override
    {
        x *= scale;
        y *= scale;
        const float light = band(1.8f * (x * std::cos(t * 0.22f) + y * std::sin(t * 0.22f))) *
                            band(1.5f * (y * std::cos(t * 0.22f) - x * std::sin(t * 0.22f))) *
                            shimmer(x, y, t);
        return Flow::multiply(colorAt(x - y + t * 0.16f), light);
    }
};
REGISTER_ANIMATION(DiscoBallAnimation)

} // namespace
