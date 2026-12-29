#ifndef PIN_H
#define PIN_H

// ======================================
// HARDWARE PIN CONFIGURATION (ESP32-WROOM-32)
// ======================================
// Change these values if you connect your components to different GPIOs.
// Avoid input-only pins (GPIO 34, 35, 36, 39) for outputs like the buzzer.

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

// LCD power pins:
//   - VCC -> VIN / 5V (most 16x2 LCD backlights require 5V)
//   - GND -> GND
// Note: Most I2C LCD backpacks pull SDA/SCL up to 5V. For long-term ESP32
// safety (3.3V logic), consider using a bidirectional I2C logic level shifter.

#endif
