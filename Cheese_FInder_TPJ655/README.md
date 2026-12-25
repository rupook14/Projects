# 🧀 Cheese Finder

**10 pieces of cheese · 40 traps · 3 lives**

Cheese Finder is a handheld puzzle game built around an ESP32, a custom PCB, and a 3D-printed enclosure. Each tile gives you two clues. Its colour tells you how close you are to cheese, and its number tells you how many traps surround it.

<p align="center">
  <img src="images/handheld.jpeg" width="620" alt="Assembled Cheese Finder handheld with the TFT screen in the centre and joystick on the right">
</p>

## How to play

Move the joystick to select a tile and press it to reveal what's underneath. Collect all 10 pieces of cheese to win. Revealing an empty tile with no neighbouring traps automatically opens the surrounding safe area.

| Tile colour | Distance to the nearest uncollected cheese |
| --- | --- |
| 🟥 Red | 1 step or less |
| 🟨 Yellow | 2 steps |
| 🟩 Green | 3 steps |
| ⬜ White | More than 3 steps |

A **red tile showing 2** means cheese is close, but two neighbouring tiles contain traps. Use the numbers on nearby tiles to decide where to move next.

### Escape a trap

A trap costs one life. If you still have a life left, you have **five seconds** to escape. Tap the joystick button repeatedly to fill the meter before it drains. Holding the button counts as a single press. If the meter empties, time runs out, or you lose your last life, the round ends.

## Controls

| Input | Action |
| --- | --- |
| Joystick | Move the cursor |
| Joystick button | Reveal a tile or tap repeatedly to escape |
| Pressure sensor | Pause or resume play |
| Volume knob | Adjust the speaker volume |
| Turn the handheld 180° | Flip the board for left- or right-handed play when rotation is unlocked |
| Power button | Enter deep sleep or wake up and start a new round |

## Inside the handheld

| Enclosure design | Internal wiring |
| :---: | :---: |
| ![CAD model of the enclosure with display and control cutouts](images/enclosure.png) | ![Open enclosure showing the wiring between the PCB and front panel](images/wiring.jpeg) |
| **Populated PCB** | **Copper traces and solder joints** |
| ![ESP32 and components mounted on the custom board](images/pcb.jpeg) | ![Underside of the fabricated circuit board](images/traces.jpeg) |

The ESP32 reads the joystick and pressure sensor through ADC1 so they remain available while Wi-Fi is active. The TFT display uses SPI, while the LIS3DHTR accelerometer and DRV2605L haptic driver share an I²C bus.

The firmware plays sound effects through the ESP32's internal DAC and an amplified speaker. Different vibration patterns distinguish a normal reveal, a cheese pickup, and a trap.

## Build and run

The firmware uses **C++**, the **Arduino framework**, and **PlatformIO**. These instructions assume the project’s custom wiring and display configuration.

1. Open the folder containing `platformio.ini` in VS Code with the PlatformIO extension installed.
2. Connect the ESP32 over USB. If `upload_port` is set to `COM3`, change it to your board's port or remove the line for automatic detection.
3. From a PlatformIO terminal in the project folder, run the following commands.

```sh
pio run
pio run --target upload
pio device monitor --baud 115200
```

PlatformIO installs the libraries listed in `platformio.ini`. Keep `data/index.html` in place because the build embeds the dashboard in the firmware.

## Local Wi-Fi dashboard

1. Connect your phone or computer to **ESP32-DASH**. Stay connected if your device warns that the network has no internet access.
2. Open the IP address printed in the serial monitor in a browser.
3. Adjust the speaker volume or RGB LED brightness, flip or lock the display, or restart the round.

The ESP32 serves the dashboard directly. The web volume setting scales the physical knob setting, so turn up the knob if the speaker is silent.

---

**Nahian Ibne Monir** · Computer Engineering Technology · Seneca Polytechnic  
TPJ655 · Team A11
