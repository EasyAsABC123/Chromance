#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <vector>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>
#include "Arduino.h"
#include "AnimationController.h"
#include "animations/Animation.h"
#include "LedController.h"
#include "mocks/Arduino.h"
#include "mocks/SPIFFS.h"
#include "Configuration.h"
#include "Topology.h"
#include "helpers/SleepRaceValidation.h"

namespace ArduinoMock
{
  unsigned long _millis = 0;
}

HardwareSerial Serial;
SPIFFSFS SPIFFS;

struct Point
{
  int x;
  int y;
};

// Map of Node ID to approximate (x, y) coordinates for visualization
// Scaled for terminal (X ~ 0-80, Y ~ 0-25)
Point getNodePos(int n)
{
  switch (n)
  {
  // Top
  case 0:
    return {20, 1};
  case 1:
    return {40, 1};
  case 2:
    return {60, 1};

  // Second Row
  case 3:
    return {10, 4};
  case 4:
    return {30, 4};
  case 5:
    return {50, 4};
  case 6:
    return {70, 4};

  // Third Row
  case 7:
    return {20, 7};
  case 8:
    return {40, 7};
  case 9:
    return {60, 7};

  // Fourth Row
  case 10:
    return {10, 10};
  case 11:
    return {30, 10};
  case 12:
    return {50, 10};
  case 13:
    return {70, 10};

  // Fifth Row
  case 14:
    return {20, 13};
  case 15:
    return {40, 13};
  case 16:
    return {60, 13};

  // Sixth Row
  case 17:
    return {30, 16};
  case 18:
    return {50, 16};

  // Seventh Row
  case 19:
    return {20, 19};
  case 20:
    return {40, 19};
  case 21:
    return {60, 19};

  // Eighth Row
  case 22:
    return {30, 22};
  case 23:
    return {50, 22};

  // Bottom
  case 24:
    return {40, 25};

  default:
    return {0, 0};
  }
}

struct Pixel
{
  char ch;
  uint8_t r, g, b;
};

enum class Colors { Expected, Output, Compare };

using Canvas = std::vector<std::vector<Pixel>>;

void renderFrame(Canvas &canvas, const LedController::Frame &frame, int offset, int width, bool wiring)
{
  // Draw Segments
  for (int s = 0; s < Constants::NUMBER_OF_SEGMENTS; s++)
  {
    int nodeA = Topology::segmentConnections[s][0];
    int nodeB = Topology::segmentConnections[s][1];

    Point pA = getNodePos(nodeA);
    Point pB = getNodePos(nodeB);

    // Interpolate LEDs
    for (int i = 0; i < Constants::LEDS_PER_SEGMENT; i++)
    {
      float t = (float)i / (Constants::LEDS_PER_SEGMENT - 1);
      int x = (pB.x + (pA.x - pB.x) * t) * width / 80;
      int y = pB.y + (pA.y - pB.y) * t;

      if (x >= 0 && x < width && y >= 0 && y < 26)
      {
        x += offset;
        byte r = frame[s][i][0];
        byte g = frame[s][i][1];
        byte b = frame[s][i][2];

        // If LED is lit, use block char, else use a faint dot or line char
        if (r || g || b)
        {
          canvas[y][x] = {'*', r, g, b}; // 'O' or '*' for lit LED
        }
        else if (!wiring)
        {
          if (canvas[y][x].ch == ' ') canvas[y][x] = {'.', 25, 25, 25};
        }
        else
        {
          // Use data line color for unlit segment path
          if (canvas[y][x].ch == ' ')
          {
            int stripIdx = Topology::ledAssignments[s][0];
            uint8_t dimR = 0, dimG = 0, dimB = 0;

            switch (stripIdx)
            {
            case Constants::RED_INDEX:
              dimR = 60;
              break;
            case Constants::GREEN_INDEX:
              dimG = 60;
              break;
            case Constants::BLUE_INDEX:
              dimB = 60;
              break;
            case Constants::BLACK_INDEX:
              dimR = 40;
              dimG = 40;
              dimB = 40;
              break;
            }

            canvas[y][x] = {'.', dimR, dimG, dimB};
          }
        }
      }
    }
  }

  // Draw Nodes (optional, purely visual markers)
  for (int n = 0; n < Constants::NUMBER_OF_NODES; n++)
  {
    Point p = getNodePos(n);
    p.x = p.x * width / 80;
    if (p.x >= 0 && p.x < width && p.y >= 0 && p.y < 26)
    {
      // White box for nodes
      canvas[p.y][p.x + offset] = {'#', 255, 255, 255};
    }
  }
}

void printDisplay(LedController &ledController, AnimationController &animController, Colors mode)
{
  const int width = mode == Colors::Compare ? 40 : 80;
  Canvas canvas(26, std::vector<Pixel>(80, {' ', 0, 0, 0}));
  if (mode != Colors::Output) renderFrame(canvas, ledController.expectedFrame(), 0, width, mode == Colors::Expected);
  if (mode != Colors::Expected) renderFrame(canvas, ledController.outputFrame(), mode == Colors::Compare ? width : 0, width, false);

  // Buffer output to reduce flickering
  std::stringstream ss;
  ss << "\033[H"; // Move cursor to home
  ss << "Chromance Emulator (Time: " << millis() << "ms)" << "\n";

  std::string animName = "None";
  byte currentAnim = animController.getCurrentAnimation();
  Animation *anim = animController.getAnimation(currentAnim);
  if (anim)
  {
    animName = anim->getName();
  }
  else if (currentAnim != 255)
  {
    animName = "Unknown (" + std::to_string(currentAnim) + ")";
  }

  ss << "Animation: " << animName
     << " | Active Ripples: " << animController.getActiveRippleCount() << "\n";

  if (mode != Colors::Output) ss << std::left << std::setw(width) << "Expected RGB";
  if (mode != Colors::Expected) ss << "LED output (calibrated + limited)";
  ss << "\n";

  for (int y = 0; y < 26; y++)
  {
    for (int x = 0; x < 80; x++)
    {
      Pixel p = canvas[y][x];
      if (p.ch == ' ')
      {
        ss << " ";
      }
      else
      {
        // ANSI Color
        ss << "\033[38;2;" << (int)p.r << ";" << (int)p.g << ";" << (int)p.b << "m" << p.ch << "\033[0m";
      }
    }
    ss << "\n";
  }
  ss << "\033[J"; // Clear rest of screen
  std::cout << ss.str() << std::flush;
}

// Capture the physical mock strips, including every intermediate latch while
// the four strips transition. Simulate 33 ms frames without wall-clock sleeps.
int captureOutput(LedController &leds, AnimationController &controller,
                  const std::string &path, unsigned long duration, Colors mode)
{
  std::ofstream out(path);
  if (!out) return 1;
  out << "ms,peak_mA";
  for (const auto &segment : Topology::segmentConnections)
  {
    const auto &top = Topology::nodePositions[segment[0]];
    const auto &bottom = Topology::nodePositions[segment[1]];
    for (int i = 0; i < Constants::LEDS_PER_SEGMENT; ++i)
    {
      const float f = float(i) / (Constants::LEDS_PER_SEGMENT - 1);
      auto column = [&](const char *prefix) {
        out << "," << prefix << bottom.x + f * (top.x - bottom.x)
            << ":" << bottom.y + f * (top.y - bottom.y);
      };
      if (mode == Colors::Compare) column("expected_");
      column(mode == Colors::Compare ? "output_" : "");
    }
  }
  out << "\n";

  double peak = 0;
  for (int strip = 0; strip < Constants::NUMBER_OF_STRIPS; ++strip)
    leds.getStrip(strip)->onShow = [&]() {
      unsigned long sum = 0;
      for (int i = 0; i < Constants::NUMBER_OF_STRIPS; ++i)
        for (uint32_t c : leds.getStrip(i)->latchedPixels)
          sum += ((c >> 16) & 255) + ((c >> 8) & 255) + (c & 255);
      const double mA = Constants::CONTROLLER_CURRENT_MA +
          Constants::NUM_OF_PIXELS * Constants::LED_IDLE_CURRENT_MA + sum * (20.0 / 255);
      peak = std::max(peak, mA);
    };

  bool overBudget = false;
  for (unsigned long t = 0; t < duration; t += 33)
  {
    peak = 0;
    controller.update();
    overBudget |= peak > Constants::MAX_CURRENT_MA;
    out << std::dec << t << "," << std::fixed << std::setprecision(4) << peak << std::hex;
    for (int s = 0; s < Constants::NUMBER_OF_SEGMENTS; ++s)
    {
      const auto &map = Topology::ledAssignments[s];
      const auto &pixels = leds.getStrip(map[0])->latchedPixels;
      for (int i = 0; i < Constants::LEDS_PER_SEGMENT; ++i)
      {
        if (mode != Colors::Output)
        {
          const auto &rgb = leds.expectedFrame()[s][i];
          out << "," << std::setw(6) << std::setfill('0')
              << ((rgb[0] << 16) | (rgb[1] << 8) | rgb[2]);
        }
        if (mode != Colors::Expected)
          out << "," << std::setw(6) << std::setfill('0')
              << pixels.at(map[2] + (map[1] > map[2] ? i : -i));
      }
    }
    out << "\n";
    ArduinoMock::advanceMillis(33);
  }
  for (int strip = 0; strip < Constants::NUMBER_OF_STRIPS; ++strip)
    leds.getStrip(strip)->onShow = nullptr;
  out.close();
  if (overBudget) std::cerr << "Modeled current exceeded firmware limit.\n";
  return overBudget || !out ? 1 : 0;
}

int main(int argc, char *argv[])
{
  std::string capturePath;
  std::string colors;
  long duration = 0;
  bool durationSet = false;
  bool listOnly = false;
  bool validateSleep = false;
  int forceAnimation = -1;
  bool animationSet = false;
  float timeSpeed = 1.0f;
  bool speedSet = false;

  std::vector<std::string> positionalArgs;
  for (int i = 1; i < argc; ++i)
  {
    std::string arg = argv[i];
    if (arg == "--colors")
    {
      colors = ++i < argc ? argv[i] : "";
      if (colors != "expected" && colors != "output" && colors != "compare")
      {
        std::cerr << "Use --colors expected|output|compare\n";
        return 1;
      }
    }
    else if (arg == "--capture" && i + 1 < argc)
    {
      capturePath = argv[++i];
    }
    else if (arg == "--validate-sleep")
    {
      validateSleep = true;
    }
    else if (arg == "-l" || arg == "--list")
    {
      listOnly = true;
    }
    else if (arg == "-m" || arg == "--multiplier" || arg == "--speed")
    {
      if (i + 1 < argc)
      {
        timeSpeed = std::stof(argv[++i]);
        speedSet = true;
      }
    }
    else if (arg == "-d" || arg == "--duration")
    {
      if (i + 1 < argc)
      {
        duration = std::stol(argv[++i]);
        durationSet = true;
      }
    }
    else if (arg == "-a" || arg == "--animation")
    {
      if (i + 1 < argc)
      {
        forceAnimation = std::stoi(argv[++i]);
        animationSet = true;
      }
    }
    else
    {
      positionalArgs.push_back(arg);
    }
  }

  if (!durationSet && positionalArgs.size() > 0)
    duration = std::stol(positionalArgs[0]);
  if (!animationSet && positionalArgs.size() > 1)
    forceAnimation = std::stoi(positionalArgs[1]);
  if (!speedSet && positionalArgs.size() > 2)
    timeSpeed = std::stof(positionalArgs[2]);

  std::cout << "Starting Chromance Test Suite..." << std::endl;
  if (duration > 0)
    std::cout << "Running for " << duration << " ms" << std::endl;
  if (timeSpeed != 1.0f)
    std::cout << "Time multiplier: " << timeSpeed << "x" << std::endl;

  Configuration configuration;
  LedController ledController;
  AnimationController animationController(ledController, configuration);

  // Setup
  std::srand(std::time(0));
  ledController.begin();
  animationController.init();

  if (validateSleep)
  {
    const auto unsafe = SleepRaceValidation::run(ledController, animationController, false);
    std::cout << "Unguarded control: frame finishes after blackout; pixels "
              << (unsafe.allPixelsBlack ? "black" : "relit") << "\n";
    const auto guarded = SleepRaceValidation::run(ledController, animationController, true);
    std::cout << "Render barrier: waited=" << guarded.waitedForFrame
              << ", all physical pixels black=" << guarded.allPixelsBlack
              << ", later frame blocked=" << guarded.laterFrameBlocked << "\n";
    std::cout << "Host validation covers ordering and buffers; GPIO/RMT require hardware.\n";
    return !unsafe.allPixelsBlack && guarded.waitedForFrame &&
        guarded.allPixelsBlack && guarded.laterFrameBlocked ? 0 : 1;
  }

  // Print available animations
  std::cout << "\nAvailable Animations:" << std::endl;
  for (int i = 0; i < animationController.getAnimationCount(); i++)
  {
      Animation* anim = animationController.getAnimation(i);
      if (anim) std::cout << i << ": " << anim->getName() << std::endl;
  }
  std::cout << "----------------------\n" << std::endl;
  if (listOnly) return 0;

  if (forceAnimation >= 0)
  {
    std::string animName = "Unknown";
    Animation *anim = animationController.getAnimation(forceAnimation);
    if (anim)
      animName = anim->getName();

    std::cout << "Forcing animation " << forceAnimation << " (" << animName << ")" << std::endl;

    animationController.setAutoSwitching(false);
    animationController.startAnimation(forceAnimation);
  }
  else
  {
    // Fast forward for random mode
    ArduinoMock::advanceMillis(2000);
  }

  if (colors.empty()) colors = capturePath.empty() ? "expected" : "output";
  const Colors mode = colors == "compare" ? Colors::Compare :
                      colors == "output" ? Colors::Output : Colors::Expected;
  if (!capturePath.empty())
  {
    if (duration <= 0 || !animationController.getAnimation(forceAnimation) || timeSpeed != 1.0f)
    {
      std::cerr << "Capture requires a valid animation, positive duration and 1x speed.\n";
      return 1;
    }
    return captureOutput(ledController, animationController, capturePath, duration, mode);
  }

  // Loop
  int frames = 0;
  unsigned long startMillis = millis();

  // Hide cursor
  std::cout << "\033[?25l" << std::flush;

  while (true)
  {
    if (duration > 0 && (millis() - startMillis > duration))
    {
      break;
    }

    animationController.update();

    // Visualize
    if (frames % 2 == 0)
    { // 15fps update rate for terminal
      printDisplay(ledController, animationController, mode);
    }
    frames++;

    // Advance time
    ArduinoMock::advanceMillis((unsigned long)(33 * timeSpeed)); // ~30fps
    std::this_thread::sleep_for(std::chrono::milliseconds(33));
  }

  // Show cursor again
  std::cout << "\033[?25h" << std::endl;

  return 0;
}
