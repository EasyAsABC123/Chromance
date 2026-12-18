#ifndef ANIMATION_H
#define ANIMATION_H

#include <Arduino.h>
#include <cmath>
#include "../Holiday.h"
#include "../ripple.h"
#include "../Constants.h"

#include <ArduinoJson.h>

class AnimationController;

class Animation
{
public:
  Animation(AnimationController &controller, bool enabled = true) : controller(controller), enabled(enabled) {}
  virtual ~Animation() {}

  virtual void run() = 0;
  virtual void update() {}
  virtual void stop() {}
  virtual bool canBePreempted() { return true; }
  virtual bool isFinished() { return true; }
  bool isEnabled() const { return enabled; }
  virtual const char *getName() const = 0;
  virtual Holiday holiday() const { return Holiday::None; }
  // None denotes the year-round playlist. Shared effects can also
  // participate in more than one holiday without a second instance.
  virtual bool inPlaylist(Holiday list) const { return holiday() == list; }
  virtual bool hasConfig() const { return false; }
  virtual void getConfig(JsonObject &doc) {
      doc["enabled"] = enabled;
  }
  virtual void setConfig(const JsonObject &doc) {
      if (doc["enabled"].is<bool>()) {
          enabled = doc["enabled"];
      }
  }

protected:
  static float configNumber(const JsonObject& doc, const char* key, float current,
                            float low, float high) {
      if (!doc[key].is<float>()) return current;
      const float value = doc[key].as<float>();
      if (!std::isfinite(value)) return current;
      return value < low ? low : (value > high ? high : value);
  }

  AnimationController &controller;
  bool enabled;
};

#endif
