#ifndef HEARTBEAT_ANIMATION_H
#define HEARTBEAT_ANIMATION_H

#include "Animation.h"

class HeartbeatAnimation : public Animation
{
public:
  HeartbeatAnimation(AnimationController &controller) : Animation(controller, Constants::heartbeatEnabled) {}
  void run() override;
  void update() override;
  bool isFinished() override;
  bool canBePreempted() override;
  bool inPlaylist(Holiday list) const override {
      return list == Holiday::None || list == Holiday::Valentine;
  }
  const char *getName() const override { return "Heartbeat"; }

private:
  uint32_t startTime = 0;
  bool maskReady = false;
  byte pulseLevels[Constants::NUMBER_OF_SEGMENTS][Constants::LEDS_PER_SEGMENT];
  void buildPulseMask();
};

#endif
