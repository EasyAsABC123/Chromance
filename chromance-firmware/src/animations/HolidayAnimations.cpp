#include "SmoothAnimation.h"
#include "../AnimationRegistry.h"

namespace {
// A soft stripe with a dark gap on either side.
float band(float phase)
{
    return Flow::smoothstep(1 - 3 * std::fabs(phase - std::round(phase)));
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
                              Flow::smoothstep(1 - std::fabs(radius - 0.63f - beat * 0.09f) * 3.8f));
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
        return Flow::multiply(colorAt(stripe / 3), band(stripe));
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
        return Flow::multiply(colorAt(ribbon / 6), band(ribbon));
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
        return Flow::multiply(colorAt(radius + t * 0.1f), band(ring) * (0.22f + 0.78f * glint * glint));
    }
};
REGISTER_ANIMATION(MidnightSparksAnimation)

} // namespace
