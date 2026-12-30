# BirthdayMelody 🎂

A simple, beginner-friendly **ESP32-WROOM-32** project (built with **PlatformIO**) that plays the **Happy Birthday** melody on a buzzer and displays a personalized greeting on a 16×2 I2C LCD screen.

Anyone can flash the ESP32 and personalize the birthday message directly from their web browser—no coding or software installation required.

---

## One-Click Web Flasher (No Coding Required!)

Flash your **ESP32-WROOM-32** and change the birthday person's name directly from your browser — no VS Code, no PlatformIO, and no ZIP downloads needed:

> **Recommended Browser:** Always use desktop **Google Chrome** (best experience), **Microsoft Edge**, or **Brave**. Firefox and Safari do not support USB Web Serial flashing.

👉 **[Open BirthdayMelody Web Flasher](https://ashishpandey369.github.io/BirthdayMelody/)**

1. **Enter the birthday person's name** (required — the field starts blank to unlock the Install button).
2. Plug your ESP32-WROOM-32 into your computer with a **data Micro-USB cable** and click **Install BirthdayMelody Firmware**.
3. Click **Connect & Save Name** — your entered name is saved permanently inside the ESP32!

### Wireless Control, Live Online Status & OTA Updates (After First Flash)

Once flashed, the ESP32 broadcasts its own Wi-Fi hotspot so you can manage it from **any phone or PC browser** (Chrome, Edge, Brave, Safari, or Firefox):

1. Connect to Wi-Fi network **`BirthdayMelody-Setup`**.
2. Open **`http://192.168.4.1`** in your browser.
3. View the live **ESP32 Online / Offline** indicator, LCD detection status, uptime, and connected device count.
4. Change the birthday name, trigger the melody, reset to default, or upload **`firmware.bin`** wirelessly using **OTA Firmware Update** (downloadable from the Web Flasher page).

---

## Circuit Wiring Diagram

![BirthdayMelody ESP32-WROOM-32 Pin Connections](images/circuit-wiring.jpg)

> **Quick note when wiring:** Always verify the silkscreen labels printed on your physical ESP32-WROOM-32 board (`VIN`/`5V`, `3V3`, `GND`, `D21`, `D22`, `D25`), as exact header positions vary slightly between DevKit revisions.

---

## Components & Purchase Links

Get all the parts needed to build **BirthdayMelody** here:

| Component | Qty | Notes | Purchase Link |
| --- | :---: | --- | --- |
| **ESP32-WROOM-32 Dev Board** | 1 | `esp32dev` microcontroller | [Buy Now](https://fktr.in/YbnQIr8) |
| **16×2 I2C LCD Display** | 1 | PCF8574 backpack (default address `0x27`) | [Buy Now](https://fktr.in/NqMtW9G) |
| **3-Pin Passive Buzzer Module** | 1 | `VCC`, `I/O`, `GND` passive buzzer | [Buy Now](https://fktr.in/hQPUgP2) |
| **Breadboard** | 1 | Makes prototyping neat and solder-free | [Buy Now](https://fktr.in/tMPnBJu) |
| **Jumper Wires** | 1 set | For connecting ESP32, LCD, and buzzer | [Buy Now](https://fktr.in/e0z76e5) |
| **Micro-USB Cable** | 1 | Data cable for programming & powering ESP32 | [Buy Now](https://fktr.in/9iYZtCD) |

> **Passive vs. Active Buzzer:** Use a **passive buzzer** so the ESP32 can generate different musical pitches with `tone()`. An active buzzer only makes a single fixed beep.
>
> **Optional (Recommended):** A bidirectional I2C logic level shifter (5V ↔ 3.3V) for long-term ESP32 safety when using 5V I2C LCD backpacks.

---

## Circuit Connections

These connections match the defaults defined in [`include/pin.h`](include/pin.h) and the wiring diagram above:

| Component | Component Pin | ESP32-WROOM-32 Pin | Wire Color | Notes |
| --- | --- | --- | --- | --- |
| **16×2 I2C LCD** | `VCC` | **VIN / 5V** | Red | Power (most 16×2 backlights need 5V) |
| **16×2 I2C LCD** | `GND` | **GND** | Black | Ground |
| **16×2 I2C LCD** | `SDA` | **GPIO 21** (`LCD_SDA_PIN`) | Green | Default ESP32 I2C Data |
| **16×2 I2C LCD** | `SCL` | **GPIO 22** (`LCD_SCL_PIN`) | Yellow | Default ESP32 I2C Clock |
| **Passive Buzzer Module** | `VCC` | **3V3** | Red | Power (3.3V logic safe for ESP32) |
| **Passive Buzzer Module** | `I/O` | **GPIO 25** (`BUZZER_PIN`) | Orange | Signal pin |
| **Passive Buzzer Module** | `GND` | **GND** | Black | Ground |

> **3.3V vs 5V I2C Note:** ESP32 GPIOs are **3.3V logic**. Many 16×2 I2C LCD backpacks include pull-up resistors connected to 5V. Using a bidirectional I2C logic level shifter between the ESP32 (`GPIO 21`/`22`) and the LCD (`SDA`/`SCL`) is recommended for long-term board safety.

---

## Wiring Instructions

1. **Disconnect power** (unplug the Micro-USB cable) before wiring.
2. **Connect the 16×2 I2C LCD:**
   - Wire `VCC` to ESP32 **VIN / 5V**.
   - Wire `GND` to ESP32 **GND**.
   - Wire `SDA` to **GPIO 21** (via logic level shifter if used).
   - Wire `SCL` to **GPIO 22** (via logic level shifter if used).
3. **Connect the 3-pin passive buzzer module:**
   - Wire `VCC` to ESP32 **3V3**.
   - Wire `I/O` to **GPIO 25**.
   - Wire `GND` to ESP32 **GND**.
4. **Double-check all connections**, making sure `5V` / `3V3` and `GND` are never swapped.

---

## Features

- Targets **ESP32-WROOM-32** (`esp32dev`) using **PlatformIO** and the Arduino framework.
- Plays the recognizable **Happy Birthday** melody using a passive buzzer and `tone()` / `noTone()`.
- Displays a welcome message on startup, followed by `Happy Birthday!` and the person's name.
- Automatically **centers short names** and **smoothly scrolls long names** so text never overflows the LCD.
- Repeats the melody at a comfortable interval (default: every 10 seconds) using `millis()` instead of playing non-stop.
- Checks the LCD I2C address at startup and prints helpful troubleshooting messages to the Serial Monitor (`115200` baud).
- Keeps all hardware pin settings in a separate [`include/pin.h`](include/pin.h) file for easy customization.

---

## Project Structure

```text
BirthdayMelody/
├── .github/workflows/
│   └── build-web-flasher.yml # Builds ESP32 binary & deploys Web Flasher
├── docs/
│   ├── index.html            # Browser Web Flasher + live name editor
│   └── manifest.json         # ESP Web Tools manifest
├── platformio.ini            # PlatformIO build & library configuration
├── include/
│   └── pin.h                 # All ESP32 pin and LCD settings
├── src/
│   └── main.cpp              # Main program (melody, LCD, NVS, Serial)
├── images/
│   └── circuit-wiring.jpg    # Wiring diagram
├── README.md                 # Beginner-friendly setup guide
└── LICENSE                   # MIT License
```

---

## Required Libraries

PlatformIO downloads the required library automatically from [`platformio.ini`](platformio.ini):

- **`Wire`** — Built into the ESP32 Arduino framework.
- **`marcoschwartz/LiquidCrystal_I2C@^1.1.4`** — Installed automatically on first build.

---

## PlatformIO Setup

### Option A: VS Code (Recommended for beginners)
1. Install **Visual Studio Code**.
2. Open **Extensions** and install **PlatformIO IDE**.
3. Open this folder: **File → Open Folder...** → select **`BirthdayMelody/`**.
4. PlatformIO will detect `platformio.ini` automatically and download the ESP32 platform and `LiquidCrystal_I2C` library on the first build.

### Option B: PlatformIO CLI
Install PlatformIO Core (`pip install platformio`), then run commands inside the `BirthdayMelody/` folder.

---

## How to Build & Upload

### Using VS Code
1. Connect your **ESP32-WROOM-32** board via the Micro-USB cable.
2. Click the **Build** (checkmark) icon in the bottom PlatformIO toolbar.
3. Click the **Upload** (right arrow) icon to flash the firmware.
4. Click the **Serial Monitor** (plug) icon (`115200` baud) to view startup diagnostics.

### Using PlatformIO CLI
```bash
# Build the project
pio run

# Build and upload to ESP32
pio run --target upload

# Open Serial Monitor at 115200 baud
pio device monitor -b 115200
```

After uploading, the LCD will show:
- `Welcome!` / `Birthday Melody` (for 2 seconds)
- `Happy Birthday!` / `ASHISH!` (and play the melody)

---

## How to Change the Birthday Person's Name

### Option 1: Without Recompiling (Recommended!)
Use **Step 2** on the [Web Flasher](https://ashishpandey369.github.io/BirthdayMelody/) page, **or** open any Serial Monitor at **`115200` baud** and send:

| Command | Description |
| --- | --- |
| `NAME:PRIYA` | Saves `"PRIYA"` in ESP32 NVS memory and updates the LCD immediately |
| `GETNAME` | Prints the currently saved name |
| `RESETNAME` | Resets back to the default name in `src/main.cpp` |
| `PLAY` | Plays the Happy Birthday melody immediately |
| `HELP` | Lists all available commands |

### Option 2: Change the Default Name in Code
Open [`src/main.cpp`](src/main.cpp) and edit the **single line** near the top:

```cpp
// ======================================
// DEFAULT BIRTHDAY PERSON NAME & VERSION
// ======================================
// Kept blank by default so every user sets a name via the Web Flasher,
// Wi-Fi portal (http://192.168.4.1), or Serial Monitor (NAME:<your name>).

const char DEFAULT_BIRTHDAY_NAME[] = "";
const char FIRMWARE_VERSION[] = "1.2.0";
```

Change `"ASHISH"` to any name you like (for example `"PRIYA"` or `"ALEXANDER JOHNSON"`), then upload again.

- Short names (up to 15 characters) are **centered** with `!`.
- Longer names automatically **scroll smoothly** across the bottom row.

---

## How to Change Pin Connections in `include/pin.h`

All hardware settings live in [`include/pin.h`](include/pin.h):

```cpp
// Passive buzzer 3-pin module signal pin:
//   - VCC -> 3V3 (or 5V if required by your module)
//   - I/O -> GPIO 25 (BUZZER_PIN)
//   - GND -> GND
#define BUZZER_PIN 25

// LCD I2C pins (default ESP32-WROOM-32 I2C pins)
#define LCD_SDA_PIN 21
#define LCD_SCL_PIN 22

// LCD I2C address
// Most 16x2 I2C LCD modules use 0x27. Some use 0x3F.
#define LCD_ADDRESS 0x27

// LCD screen size (number of columns and rows)
#define LCD_COLUMNS 16
#define LCD_ROWS 2
```

- **Different buzzer pin?** Change `BUZZER_PIN` to another output-capable GPIO (avoid input-only pins `34`, `35`, `36`, `39`).
- **Different I2C pins?** Change `LCD_SDA_PIN` and `LCD_SCL_PIN`.
- **Different I2C address?** Change `0x27` to `0x3F` (or your module's address).
- **20×4 LCD?** Change `LCD_COLUMNS` to `20` and `LCD_ROWS` to `4`.

---

## Troubleshooting

| Problem | Possible Cause & Fix |
| --- | --- |
| **LCD backlight is on, but screen is blank or shows solid boxes** | Turn the small blue potentiometer (contrast screw) on the back of the I2C backpack gently with a screwdriver until text appears. |
| **Nothing appears on the LCD** | Open the Serial Monitor at **`115200` baud**. If you see `No LCD found at I2C address 0x27`, check `SDA`/`SCL`/`VCC`/`GND` wiring and try changing `LCD_ADDRESS` in `include/pin.h` to `0x3F`. |
| **Buzzer makes no sound** | Confirm `VCC` is connected to **3V3**, `I/O` to **GPIO 25** (`BUZZER_PIN`), and `GND` to **GND**. Make sure you are using a **passive buzzer**. |
| **Buzzer only makes a flat beep (no melody)** | You are likely using an **active buzzer**. Replace it with a **passive buzzer**. |
| **Upload stuck at `Connecting...`** | Hold down the **BOOT** button on your ESP32 board while PlatformIO begins uploading, then release once flashing starts. |
| **Serial Monitor shows garbled text** | Set the baud rate to **`115200`** (matching `monitor_speed = 115200` in `platformio.ini`). |

---

## Additional Project Photos

Add photos of your completed build to the [`images/`](images/) folder and uncomment these placeholders:

- `images/lcd-greeting.jpg` — Close-up photo of your LCD displaying the birthday greeting
- `images/finished-project.jpg` — Completed BirthdayMelody project

<!-- Uncomment these lines once you add your photos:
![LCD Greeting](images/lcd-greeting.jpg)
![Finished Project](images/finished-project.jpg)
-->

---

## License

This project is open source and available under the [MIT License](LICENSE).
