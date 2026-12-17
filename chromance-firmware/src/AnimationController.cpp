#include "AnimationController.h"
#include "AnimationRegistry.h"
#include "animations/Animation.h"
#include "RuntimeLock.h"

AnimationController::AnimationController(LedController &controller, Configuration &config)
    : ledController(controller), configuration(config)
{
  for (int i = 0; i < Constants::NUMBER_OF_RIPPLES; i++)
  {
    ripples[i] = Ripple(i);
  }
}

AnimationController::~AnimationController()
{
  for (auto anim : animations)
  {
    if (anim != nullptr)
    {
      delete anim;
    }
  }
  animations.clear();
}

void AnimationController::recalculateAutoPulseTypes()
{
  RuntimeLock guard;
  numberOfAutoPulseTypes = 0;
  for (auto anim : animations)
  {
    if (anim != nullptr && anim->isEnabled() && anim->inPlaylist(Holiday::None))
    {
      numberOfAutoPulseTypes++;
    }
  }
}

void AnimationController::init()
{
  RuntimeLock guard;
  if (animations.empty())
  {
    auto entries = AnimationRegistry::getInstance().getSortedEntries();
    for (const auto &entry : entries)
    {
        // Leave retired IDs empty so later presets retain their indexes.
        const size_t id = AnimationRegistry::stableId(entry.name);
        if (animations.size() < id) animations.resize(id, nullptr);
        animations.push_back(entry.factory(*this));
    }
  }

  recalculateAutoPulseTypes();

  baseColor = random(0xFFFF);
  lastRandomPulse = millis();
}

void AnimationController::update()
{
  RuntimeLock guard;
  if (autoResumePending &&
      uint32_t(uint32_t(millis()) - manualPauseStartedAt) >=
          uint32_t(configuration.getAutoResumeMinutes()) * 60000U)
  {
    // Resume through the normal scheduling path below; never run an effect
    // twice or advance a ripple twice when the manual window expires.
    setAutoSwitching(true);
  }
  // Fade all dots to create trails
  float decay = 0.97f;
  ledController.fade(decay);

  // Advance ripples
  for (int i = 0; i < Constants::NUMBER_OF_RIPPLES; i++)
  {
    ripples[i].advance(ledController);
  }

  // Update current animation
  if (currentAutoPulseType < animations.size() && animations[currentAutoPulseType])
  {
    animations[currentAutoPulseType]->update();
  }

  // Check for new animation trigger
  if (millis() - lastRandomPulse >= Constants::randomPulseTime)
  {
    bool readyToSwitch = true;

    if (currentAutoPulseType < animations.size() && animations[currentAutoPulseType])
    {
      // A new rocket or fuel cycle must not extend a shared holiday slot.
      Animation *active = animations[currentAutoPulseType];
      const Holiday event = activeHoliday();
      const bool slotOver = autoSwitching && event != Holiday::None && active->inPlaylist(event) &&
                            millis() - lastAutoPulseChange >= Constants::RIPPLE_TIMEOUT;
      if (!slotOver && !active->canBePreempted() && !active->isFinished())
      {
        readyToSwitch = false;
      }
    }

    if (readyToSwitch)
    {
      if (autoSwitching)
      {
        const byte previous = currentAutoPulseType;
        const byte next = getNextAnimation();
        // Continuous effects keep their phase throughout their 30-second slot.
        // Finite effects can still launch a new pulse every two seconds.
        if (previous != next ||
            (previous < animations.size() && animations[previous]->isFinished()))
        {
          baseColor = random(0xFFFF);
          if (next == 255)
          {
            animations[previous]->stop();
            currentAutoPulseType = 255;
            for (auto &ripple : ripples) ripple.state = STATE_DEAD;
            ledController.clear();
            notifyStateChange();
          }
          else startAnimation(next);
        }

        lastRandomPulse = millis();
      }
      else
      {
        // Manual mode
        if (currentAutoPulseType < animations.size() && animations[currentAutoPulseType] && animations[currentAutoPulseType]->isFinished())
        {
          rollNewBaseColor();
          animations[currentAutoPulseType]->run();
          lastRandomPulse = millis();
        }
      }
    }
  }

  // Present this frame, after the animation has rendered it.
  ledController.show();
}

void AnimationController::rollNewBaseColor()
{
  unsigned int prev = baseColor;
  int attempts = 0;
  do {
    baseColor = random(0xFFFF);
  } while (baseColor == prev && attempts++ < 16);
  if (baseColor == prev)
    baseColor = (prev + 0x8000) & 0xFFFF;
}

void AnimationController::setLocalDate(int month, int day)
{
  RuntimeLock guard;
  if (month == localMonth && day == localDay) return;
  localMonth = month;
  localDay = day;
  notifyStateChange();
}

Holiday AnimationController::activeHoliday() const
{
  return holidayForDate(localMonth, localDay, configuration.getEventLeadDays());
}

bool AnimationController::holidayExclusive() const
{
  return configuration.isEventModeEnabled() && holidayForDate(localMonth, localDay, 7) != Holiday::None;
}

byte AnimationController::getNextAnimation()
{
  const Holiday event = activeHoliday();
  const bool exclusive = holidayExclusive();
  const Holiday lead = exclusive ? Holiday::None : event;
  if (lead != mixedEvent)
  {
    mixedEvent = lead;
    mixedSlot = 0;
  }
  const byte current = currentAutoPulseType;
  Animation *active = getAnimation(current);
  const bool enabled = active && active->isEnabled();
  const bool regular = enabled && active->inPlaylist(Holiday::None);
  const bool seasonal = enabled && event != Holiday::None && active->inPlaylist(event);
  if ((seasonal || (regular && !exclusive)) &&
      millis() - lastAutoPulseChange < Constants::RIPPLE_TIMEOUT) return current;

  // During a lead-in, matching shared effects belong to the holiday
  // group only. The regular slot must not advance the holiday cursor.
  int regularCount = numberOfAutoPulseTypes;
  if (mixedEvent != Holiday::None)
    for (const auto *anim : animations)
      if (anim && anim->isEnabled() && anim->inPlaylist(Holiday::None) && anim->inPlaylist(event))
        --regularCount;

  // Reserve one random regular slot per ten, always opening with the
  // holiday. Count full slots even when only one effect is enabled.
  bool playHoliday = event != Holiday::None;
  if (mixedEvent != Holiday::None && regularCount)
  {
    constexpr byte blockSize = 10;
    if (mixedSlot == 0) regularSlot = random(1, blockSize);
    playHoliday = mixedSlot != regularSlot;
    mixedSlot = (mixedSlot + 1) % blockSize;
    lastAutoPulseChange = millis();
  }

  if (playHoliday)
  {
    const byte previous = seasonal ? current : lastHolidayEffect;
    const size_t start = previous < animations.size() && animations[previous]->inPlaylist(event)
        ? previous + 1 : 0;
    for (size_t offset = 0; offset < animations.size(); ++offset)
    {
      const byte i = (start + offset) % animations.size();
      if (animations[i] && animations[i]->inPlaylist(event) && animations[i]->isEnabled())
      {
        lastHolidayEffect = i;
        return i;
      }
    }
    if (exclusive) return 255;
  }

  const int choices = regularCount - (regular && !seasonal ? 1 : 0);
  if (choices <= 0) return regular ? current : 255;
  int selected = random(choices);
  for (byte i = 0; i < animations.size(); ++i)
  {
    if (i == current || !animations[i] || !animations[i]->isEnabled() || !animations[i]->inPlaylist(Holiday::None) ||
        (mixedEvent != Holiday::None && animations[i]->inPlaylist(event)))
      continue;
    if (selected-- == 0) return i;
  }
  return 255;
}

void AnimationController::startAnimation(byte animation)
{
  RuntimeLock guard;
  if (animation >= animations.size() || !animations[animation]) return;
  if (animation != currentAutoPulseType)
  {
    if (currentAutoPulseType < animations.size() && animations[currentAutoPulseType])
      animations[currentAutoPulseType]->stop();
    // A different effect owns a fresh canvas and ripple pool. Re-running the
    // same finite effect intentionally preserves overlapping pulses/trails.
    for (auto &ripple : ripples) ripple.state = STATE_DEAD;
    Ripple::runnerNode = -1;
    ledController.clear();
    lastAutoPulseChange = millis();
  }
  currentAutoPulseType = animation;
  if (animation < animations.size() && animations[animation])
  {
    animations[animation]->run();
  }
  notifyStateChange();
}

void AnimationController::changeAnimation(byte animation)
{
  RuntimeLock guard;
  if (!getAnimation(animation)) return;
  if (!autoSwitching) restartAutoResumeTimer();
  rollNewBaseColor();
  startAnimation(animation);
}

uint32_t AnimationController::getRandomColor()
{
  return ledController.ColorHSV(baseColor, 255, 255);
}

float AnimationController::getSpeed()
{
  return random(500, 800) / 1000.0f;
}

void AnimationController::startRipple(int node, int direction, uint32_t color, float speed, unsigned long lifespan, RippleBehavior behavior)
{
  for (int j = 0; j < Constants::NUMBER_OF_RIPPLES; j++)
  {
    if (ripples[j].state == STATE_DEAD)
    {
      ripples[j].start(
          node,
          direction,
          color,
          speed,
          lifespan,
          behavior);
      break;
    }
  }
}

byte AnimationController::getLastNode()
{
  return lastAutoPulseNode;
}

void AnimationController::setLastNode(byte node)
{
  lastAutoPulseNode = node;
}

LedController &AnimationController::getLedController()
{
  return ledController;
}

unsigned int AnimationController::getBaseColor()
{
  return baseColor;
}

int AnimationController::getActiveRippleCount() const
{
  int count = 0;
  for (int i = 0; i < Constants::NUMBER_OF_RIPPLES; i++)
  {
    if (ripples[i].state != STATE_DEAD)
    {
      count++;
    }
  }
  return count;
}

void AnimationController::setAutoSwitching(bool enabled)
{
  RuntimeLock guard;
  autoSwitching = enabled;
  if (enabled) autoResumePending = false;
  else restartAutoResumeTimer();
  notifyStateChange();
}

void AnimationController::restartAutoResumeTimer()
{
  manualPauseStartedAt = uint32_t(millis());
  autoResumePending = configuration.getAutoResumeMinutes() > 0;
}

void AnimationController::onAutoResumeSettingChanged()
{
  RuntimeLock guard;
  if (!autoSwitching) restartAutoResumeTimer();
  notifyStateChange();
}

uint32_t AnimationController::getAutoResumeRemainingSeconds() const
{
  if (!autoResumePending) return 0;
  const uint32_t duration = uint32_t(configuration.getAutoResumeMinutes()) * 60000U;
  const uint32_t elapsed = uint32_t(uint32_t(millis()) - manualPauseStartedAt);
  return elapsed >= duration ? 0 : (duration - elapsed + 999U) / 1000U;
}

Ripple &AnimationController::getRipple(int index)
{
  if (index < 0 || index >= Constants::NUMBER_OF_RIPPLES)
  {
    return ripples[0];
  }
  return ripples[index];
}

Animation *AnimationController::getAnimation(int index)
{
  if (index < 0 || index >= animations.size())
  {
    return nullptr;
  }
  return animations[index];
}

void AnimationController::notifyStateChange()
{
  if (stateChangeCallback)
  {
    stateChangeCallback(currentAutoPulseType, autoSwitching);
  }
}
