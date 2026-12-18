# Chromance Firmware

This is the official open-source firmware for the Chromance wall art by Zack Freedman. It is designed to be highly customizable, easy to develop for, and robust. It features a variety of animations, a web interface for control, and a powerful set of tools for local development and testing.

## Table of Contents
- [Architecture](#architecture)
- [Hardware Setup](#hardware-setup)
- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Initial Setup & Flashing](#initial-setup--flashing)
- [Development & Testing](#development--testing)
  - [Unit Tests](#unit-tests)
  - [CLI Emulator](#cli-emulator)
  - [Creating a New Animation](#creating-a-new-animation)
- [Web Interface](#web-interface)
- [Available Animations](#available-animations)
- [Advanced Configuration](#advanced-configuration)
- [Troubleshooting](#troubleshooting)

## Architecture

The firmware is built around a modular architecture, making it easy to understand, extend, and debug.

- **`main.cpp`**: The main entry point for the firmware. It initializes all subsystems, manages WiFi connectivity (using `WiFiManager`), handles Over-the-Air (OTA) updates, and schedules the main animation loop. It utilizes both ESP32 cores for performance, with one core dedicated to animations and the other to networking and background tasks.

- **`LedController`**: A hardware abstraction layer responsible for low-level communication with the LEDs. It abstracts the specific LED type (e.g., NeoPixel, DotStar), allowing the rest of the code to work with a simple `[segment][led]` model. It holds the color data for every LED in a buffer, which is sent to the physical strips when `show()` is called.

- **`AnimationController`**: The heart of the visual engine. It manages a collection of `Animation` objects and is responsible for:
    - Cycling through animations (automatically or manually).
    - Calling the `update()` method of the currently active animation in each loop.
    - Managing global effects like "ripples" that can be triggered by animations and travel across the LED matrix.

- **`Topology`**: This is the "map" of the Chromance hardware. It's a static class containing all the information about the physical layout, including:
    - How nodes and segments are connected.
    - The mapping of logical segments to physical LED strips.
    - Pre-defined groups of nodes (e.g., `cubeNodes`, `borderNodes`) for use in animations.

- **`ChromanceWebServer`**: Provides a web interface and a WebSocket server for real-time communication. The frontend assets (HTML, CSS, JS) are stored in **`src/WebAssets.h`** as PROGMEM strings. It allows you to:
    - Change animations.
    - Adjust settings.
    - View the status of the device.
    - Stream live LED data to a web-based emulator.

- **`Constants.h`**: Contains global compile-time configuration, including pin definitions, LED counts, and system limits. This is the primary place to adjust settings for your specific hardware setup.

- **Animations (`src/animations/`)**: Each animation is a self-contained class that inherits from the `Animation` base class. It must implement an `update()` method, which is called on every frame to update the `ledColors` buffer in the `LedController`.

## Hardware Setup

Properly powering a large number of LEDs is critical for stability. Insufficient power or inadequate wiring can lead to "brownouts," where the ESP32 resets unexpectedly, especially during bright or fast-changing animations.

For detailed instructions on wiring, power supply selection, and recommended components, please refer to the **[HARDWARE_RECOMMENDATIONS.md](HARDWARE_RECOMMENDATIONS.md)** guide.

## Getting Started

This guide will walk you through compiling and uploading the firmware to your Chromance.

### Prerequisites

1.  **VSCode**: [Install Visual Studio Code](https://code.visualstudio.com/).
2.  **PlatformIO IDE**: Install the [PlatformIO IDE extension](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide) from the VSCode marketplace.
3.  **Git**: Ensure you have Git installed.

### Initial Setup & Flashing

1.  **Clone the Repository**:
    ```bash
    git clone https://github.com/EasyAsABC123/Chromance.git
    cd Chromance/chromance-firmware
    ```

2.  **Open in VSCode**:
    Open the `chromance-firmware` folder in VSCode.
    ```bash
    code .
    ```

3.  **Configure `platformio.ini`**:
    - **Board**: The default board is `esp-wrover-kit`. If you are using a different ESP32 board, change the `board` setting to match yours.
    - **Upload Method**:
        - For the very first flash, you must use USB. In the PlatformIO sidebar, select the `esp-wrover-kit-usb` environment.
        - For subsequent flashes, you can use Over-the-Air (OTA) updates. Select the `esp-wrover-kit` environment and update the `upload_port` with your device's IP address.

4.  **Build and Upload**:
    - Open the PlatformIO extension sidebar in VSCode.
    - Select the appropriate environment (`-usb` for the first time).
    - Click "Build" and then "Upload".

5.  **Connect to WiFi**:
    - On first boot, the device will create a WiFi network named `Chromance`.
    - Connect to this network with your phone or computer. A captive portal should appear.
    - Use the portal to select your home WiFi network and enter the password. The device will then connect to your network.
    - It is highly recommended to assign a static IP address to your Chromance via your router's settings. This makes OTA updates much easier.

The `esp-wrover-kit-7_1_3` environment pins the deployed official `v7.1.3` Git
tag; `esp-wrover-kit` retains 6.9.0 as an alternative. Both use Arduino 2.0.17.
Normal builds start automatic switching on boot and after timer wake. The
modeled total current limit remains 1.5 A, including controller and LED idle
allowances. Global settings include a manual-mode timeout (default 10 minutes,
0 disables automatic resume). See [recovery, sleep, and auto-resume validation](docs/Smooth_Animations.md)
for artifact identities, power assumptions, and the OTA authentication caveat.

## Development & Testing

This project includes powerful tools to help you develop and test animations without needing to constantly upload to the ESP32.

### Unit Tests

The project contains a suite of unit tests for the animation logic. These are compiled and run on your local machine.

To run the tests, execute the following script:
```bash
./run_tests.sh
```

The script runs native `make` on macOS, Linux, or inside WSL. It uses ArduinoJson
from the PlatformIO dependency directory. To use a separate installation, pass
`./run_tests.sh ARDUINOJSON_DIR=/path/to/ArduinoJson/src`.

### CLI Emulator

The best way to develop and debug animations is with the command-line emulator. It compiles the core animation logic natively and renders the LED output directly into your terminal using ANSI color codes.

**To run the emulator:**
```bash
./run_emulator.sh
```

**Emulator Options:**

You can pass arguments to control the emulation:

-   `./run_emulator.sh [duration_ms] [animation_id] [time_multiplier]`

| Flag | Argument | Description |
| :--- | :--- | :--- |
| `-d`, `--duration` | `<ms>` | Run the emulator for a specific duration in milliseconds. |
| `-a`, `--animation`| `<id>` | Force a specific animation to run. |
| `-m`, `--multiplier`| `<float>` | Speed up or slow down time (e.g., `2.0` for 2x speed). |
| `--colors` | `expected`, `output`, `compare` | Show requested RGB, calibrated and power-limited LED bytes, or both views together. |
| `--capture` | CSV path | Export frames at 1x using `-a` and `-d`. |
| `--validate-sleep` | None | Run concurrent shutdown controls and verify the final mock strip output stays black. |

**Example:** Run "Bouncing Balls" (ID 1) for 10 seconds at double speed.
```bash
./run_emulator.sh -d 10000 -a 1 -m 2.0
```

### Compare animation and LED colors

In the dashboard’s **Live emulator**, choose **Compare** and click or tap a point on either preview. Both readouts follow the same LED. The slider selects individual LEDs, including overlapping endpoints. **Match preview brightness** scales the output drawing to the expected peak channel at each LED while keeping the numeric readouts exact. **Freeze preview** holds the displayed frame while wall playback continues. LED output shows the RGB bytes sent to the strips after green correction and current limiting. Diffusers, LEDs and camera processing affect the observed color.

```bash
./run_emulator.sh -a 32 -d 10000 --colors compare
./run_emulator.sh -a 32 -d 10000 --colors compare --capture /tmp/candy.csv
```

The terminal defaults to expected colors. CSV defaults to LED output. Compare CSV alternates `expected_` and `output_` columns for each LED in segment order. The peak current always uses the physical output model.

### Creating a New Animation

1.  **Create the Animation File**:
    - Create a new `.h` and `.cpp` file in the `src/animations/` directory (e.g., `MyAnimation.h`, `MyAnimation.cpp`).

2.  **Define the Class**:
    - In the header file, define a class that inherits from `Animation`.
    - Implement the required virtual methods: `run()`, `update()`, and `getName()`.

    ```cpp
    // src/animations/MyAnimation.h
    #include "Animation.h"

    class MyAnimation : public Animation {
    public:
        MyAnimation(AnimationController& controller) : Animation(controller) {}
        void run() override;      // Called once when animation starts
        void update() override;   // Called every frame
        const char* getName() const override { return "My Animation"; }
    };
    ```

3.  **Implement the Logic**:
    - In the `.cpp` file, implement the `run()` and `update()` methods.
    - `run()` is typically used to reset state or trigger initial effects.
    - `update()` contains the per-frame logic (e.g., updating colors).

    ```cpp
    // src/animations/MyAnimation.cpp
    #include "MyAnimation.h"
    #include "../AnimationController.h"

    void MyAnimation::run() {
        // Initialize or reset state here
        update(); // Optional: render the first frame immediately
    }

    void MyAnimation::update() {
        // Your animation logic here
        // Example: Set the first LED of the first segment to red
        controller.getLedController().setPixelColor(0, 0, 255, 0, 0);
    }
    ```

4.  **Register the Animation**:
    - Include `../AnimationRegistry.h` in the animation's `.cpp` file and add
      `REGISTER_ANIMATION(MyAnimation)`.
    - Append its class name to the stable ID list in `src/AnimationRegistry.h`.
      Existing IDs must remain in place because saved configuration uses them.
    - For continuous color fields, subclass `SmoothAnimation` to reuse topology
      interpolation, elapsed-time motion, and palette controls.

5.  **Test with the Emulator**:
    - Run `./run_emulator.sh` and pass the ID of your new animation to see it in action!

### Animation Configuration (Optional)

You can allow users to configure your animation via the web interface by overriding `getConfig` and `setConfig`.

```cpp
void getConfig(JsonObject &doc) override {
    doc["speed"] = speed;
}

void setConfig(const JsonObject &doc) override {
    if (doc["speed"].is<int>()) {
        speed = doc["speed"];
    }
}
```

## Web Interface

Once connected to your network, you can access the web interface by navigating to the device's IP address in a web browser. The interface allows for real-time control of animations and settings.

## Available Animations

Five new effects emphasize smooth color flow across the wall: **Aurora** (24),
**Color Waves** (25), **Lava Lamp** (26), **Noise Drift** (27), and **Ocean Waves**
(28). Each has speed, pattern scale, brightness, and palette controls. See
[smooth animation research and controls](docs/Smooth_Animations.md).

The firmware comes with a variety of built-in animations:

- Random
- Cube
- Starburst
- Center
- Rainbow
- Chase
- Heartbeat
- Rainbow Pinwheel
- Rainbow Radiate
- Shooting Star

### Browsing playlists

**Browse playlist** opens on the scheduled holiday or the year-round rotation. Selecting a different list leaves the schedule and playback alone. The line above the selector shows what’s actually playing, even when you browse another list.

In a holiday playlist, **Also year-round** marks shared effects like Inferno. **Holiday only** means the effect only enters automatic rotation during that event. The year-round view lists each shared effect’s holidays. You can use **Play** on any available effect throughout the year. **Manual only** means the effect is disabled for automatic playback.

### Event Mode

Turn on **Event Mode** beside **Auto Switching** on the main page. The switch saves immediately and starts off by default. Choose a lead of 7–14 days in **Global Settings**. Turning the mode off preserves the selected lead (default 14 days).

With Auto Switching on, holiday effects take nine of every ten slots during the early lead when both groups are enabled. Each block opens with a holiday effect and places a random regular effect in one of the remaining nine slots. Starting seven days before the event, only that holiday’s enabled effects rotate through the end of the holiday. Each plays for 30 seconds before the next, in the order below. A seven-day lead skips the mixed rotation.

| Holiday | Effects |
| --- | --- |
| Valentine’s Day · Feb 14 | Heartbeat, Rose Pulse, Love Letters, Twin Hearts, Rose Petals, Silk Ribbons |
| Independence Day · Jul 4 | Fireworks, Liberty Waves, Patriot Pinwheel, Rocket Trails, Star Spangles, Parade March |
| Halloween · Oct 31 | Ghost Lights, Spider Web, Witch Brew, Bat Wings, Haunted Vortex |
| Christmas · Dec 25 | Inferno, Candy Cane, Snowfall, Tree Lights, Christmas Star, Sunlit Twinkle |
| New Year’s Day · Jan 1 | Fireworks, Midnight Sparks, Confetti Rain, Champagne Fizz, Clock Hands, Disco Ball |

Sunlit Twinkle, Inferno, Fireworks and Heartbeat also play year-round. Each has one entry in the UI. Disabling it affects every playlist. During a lead-in, a shared effect matching the holiday counts only toward holiday slots. Hearth Glow’s old ID 48 is reserved so later presets keep their IDs.

For example, a 14-day lead reserves 90% of slots for Christmas effects December 11–17. Christmas takes priority December 18–25. New Year’s effects take over December 26 through January 1. Dates follow the controller’s local clock.

Use **Play** to preview any effect year-round. Manual playback keeps its usual auto-resume timer. If every matching effect is disabled during the exclusive week, the wall goes dark until one is enabled or the window ends. Outside event windows or without a valid clock, Auto Switching uses regular effects.

Send `{"eventMode":true,"eventLeadDays":10}` to `POST /api/config/global` for a ten-day lead. Send `{"eventMode":false}` to switch off. Older clients can still send a lead alone, with zero meaning off.

#### Christmas effects

Candy Cane alternates red and white diagonal stripes. Christmas Star uses Starburst’s six paths with opposite pairs of white, sun yellow and light blue. Both keep their fixed colors when loading older presets. Snowfall follows Water Pour’s downhill paths with 24 slow white flakes and adjustable icy trails. Tree Lights overlaps two strands of shimmering bulbs to fill more of the wall.

#### Sunlit Twinkle

[Preview Sunlit Twinkle](docs/sunlit-twinkle.gif) in the year-round and Christmas playlists. Each light rises independently to a white or sun-gold peak and fades through amber. Speed changes the pace. Scale lengthens the tails so more lights overlap. Choose Sunlight for the original colors. The preview uses simulated post-limit output with boosted exposure and illustrative halos.

#### Checking holiday playback and power

The [CLI measurements](docs/holiday-validation.csv) cover one 30-second slot per effect at default settings. The following snapshots show the simulated strip output at 0, 0.86, 1.95, 3.37, 5.97 and 10.43 seconds. Heartbeat uses 0, 0.10, 0.26, 0.46, 0.59 and 0.83 seconds to show the double pulse. Display channels are multiplied by four for visibility. Dim gray dots mark unlit LEDs.

- [Valentine’s Day](docs/holiday-0.png) pairs pink and red pulses with mirrored hearts, petals and ribbons.
- [July Fourth](docs/holiday-1.png) uses red, white and blue stripes, rising rockets and spinning spokes.
- [Halloween](docs/holiday-2.png) uses orange and violet wisps, mirrored wings and spirals.
- [Christmas](docs/holiday-3.png) contrasts green and red ribbons with cold snow, tree lights and Inferno’s rising flames.
- [New Year’s Day](docs/holiday-4.png) combines gold and silver rings, falling confetti, rising bubbles and two moving clock hands.

To repeat the power check, run `make emulator` and then `./emulator -a 46 -d 30000 --capture /tmp/snowfall.csv`. Use `./emulator --list` to find other IDs. Capture advances the simulation by 33 ms per frame without sleeping. Each row contains elapsed milliseconds, peak modeled milliamps across the four strip updates, and the latched RGB hex values in segment order. The column labels give LED coordinates. The command exits unsuccessfully on a budget violation.

The 5 V model includes 350 mA for the controller, 560 mA for idle pixels and up to 590 mA for RGB. All 101,920 simulated strip updates stayed within 1,500 mA. Fireworks peaked at 1,499.96 mA (7.4998 W) in this run. Randomized effects vary between runs. Actual supply draw requires a meter.

## Advanced Configuration

For details on the original setup process, including pin configurations from earlier versions of the firmware, please see the [Legacy Setup Guide](docs/Legacy_Setup.md).

## Troubleshooting

- **Flickering or Device Resets**: This is almost always a power supply issue (a "brownout"). The LEDs are drawing more current than the power supply can provide, causing the voltage to drop and the ESP32 to reset.
  - **Solution**: Carefully review and follow the **[HARDWARE_RECOMMENDATIONS.md](HARDWARE_RECOMMENDATIONS.md)** guide. Ensure you have a sufficiently rated power supply, a large capacitor, and proper wiring.
