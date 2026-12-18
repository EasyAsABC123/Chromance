#include "StarburstAnimation.h"
#include "../AnimationController.h"
#include "../Topology.h"
#include "../Constants.h"
#include "../LedController.h"

uint32_t StarburstAnimation::rayColor(int direction) const
{
  return controller.getLedController().ColorHSV(
      controller.getBaseColor() + (0xFFFF / 6) * direction, 255, 255);
}

void StarburstAnimation::run()
{
  RippleBehavior behavior = random(2) ? BEHAVIOR_ALWAYS_LEFT : BEHAVIOR_ALWAYS_RIGHT;
  controller.setLastNode(Topology::starburstNode);

  for (int i = 0; i < Constants::MAX_PATHS_PER_NODE; i++)
  {
    controller.startRipple(
        Topology::starburstNode,
        i,
        rayColor(i),
        .65f * speed,
        2600,
        behavior);
  }
}

#include "../AnimationRegistry.h"
REGISTER_ANIMATION(StarburstAnimation)
