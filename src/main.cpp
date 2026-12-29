#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include "pin.h"

// ======================================
// PERSONALIZE YOUR BIRTHDAY GREETING
// ======================================
// To personalize this project, just change the name inside the quotes below!

const char BIRTHDAY_PERSON_NAME[] = "ASHISH";

// ======================================
// OPTIONAL TIMING SETTINGS
// ======================================

// Wait time between repeated melodies (in milliseconds). 10000 ms = 10 seconds.
const unsigned long REPEAT_INTERVAL_MS = 10000UL;

// Scroll speed for names longer than the LCD width (in milliseconds per character).
const unsigned long SCROLL_INTERVAL_MS = 350UL;

// Base tempo for the Happy Birthday melody (beats per minute).
const int MELODY_TEMPO_BPM = 120;

// ======================================
// MUSICAL NOTE FREQUENCIES (Hz)
// ======================================

#define NOTE_REST 0
#define NOTE_G4   392
#define NOTE_A4   440
#define NOTE_B4   494
#define NOTE_C5   523
#define NOTE_D5   587
#define NOTE_E5   659
#define NOTE_F5   698
#define NOTE_G5   784

// Traditional "Happy Birthday" melody (25 notes)
const int MELODY_NOTES[] = {
  // Hap-py birth-day to you
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_C5, NOTE_B4,
  // Hap-py birth-day to you
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_D5, NOTE_C5,
  // Hap-py birth-day dear [Name]
  NOTE_G4, NOTE_G4, NOTE_G5, NOTE_E5, NOTE_C5, NOTE_B4, NOTE_A4,
  // Hap-py birth-day to you
  NOTE_F5, NOTE_F5, NOTE_E5, NOTE_C5, NOTE_D5, NOTE_C5
};

// Note durations as fractions of a whole note (8 = eighth, 4 = quarter, 2 = half)
const int MELODY_DURATIONS[] = {
  8, 8, 4, 4, 4, 2,
  8, 8, 4, 4, 4, 2,
  8, 8, 4, 4, 4, 4, 2,
  8, 8, 4, 4, 4, 2
};

const int MELODY_LENGTH = sizeof(MELODY_NOTES) / sizeof(MELODY_NOTES[0]);

// ======================================
// GLOBAL OBJECTS & STATE
// ======================================

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

bool lcdDetected = false;
bool firstRun = true;
unsigned long lastMelodyEndMs = 0;
unsigned long lastScrollStepMs = 0;
size_t scrollOffset = 0;

// Buffer holding the formatted name line (for example: "ASHISH!")
const size_t MAX_NAME_BUFFER = 64;
char formattedName[MAX_NAME_BUFFER];

// ======================================
// HELPER FUNCTIONS
// ======================================

// Checks whether an I2C device responds at LCD_ADDRESS.
bool checkLcdAddress(uint8_t address) {
  Wire.beginTransmission(address);
  return (Wire.endTransmission() == 0);
}

// Writes a line of text to the LCD without overflowing LCD_COLUMNS.
// If the text fits, it is centered on the given row.
void printCenteredLine(uint8_t row, const char* text) {
  char line[LCD_COLUMNS + 1];
  memset(line, ' ', LCD_COLUMNS);
  line[LCD_COLUMNS] = '\0';

  size_t len = strlen(text);
  if (len > LCD_COLUMNS) {
    len = LCD_COLUMNS;
  }

  size_t startCol = (LCD_COLUMNS - len) / 2;
  memcpy(line + startCol, text, len);

  lcd.setCursor(0, row);
  lcd.print(line);
}

// Builds the formatted name string (adds "!" when a name is provided).
void prepareFormattedName() {
  size_t nameLen = strlen(BIRTHDAY_PERSON_NAME);
  if (nameLen == 0) {
    strncpy(formattedName, "Have a nice day!", MAX_NAME_BUFFER - 1);
    formattedName[MAX_NAME_BUFFER - 1] = '\0';
    return;
  }

  // Reserve 1 byte for '!' and 1 byte for the null terminator '\0'.
  size_t copyLen = nameLen;
  if (copyLen > MAX_NAME_BUFFER - 2) {
    copyLen = MAX_NAME_BUFFER - 2;
  }

  memcpy(formattedName, BIRTHDAY_PERSON_NAME, copyLen);
  formattedName[copyLen] = '!';
  formattedName[copyLen + 1] = '\0';
}

// Shows a short welcome message on power-up.
void displayWelcomeMessage() {
  if (!lcdDetected) {
    return;
  }
  lcd.clear();
  printCenteredLine(0, "Welcome!");
  printCenteredLine(1, "Birthday Melody");
  delay(2000);
}

// Displays one scrolling frame of a name that is longer than LCD_COLUMNS.
void renderScrollingNameFrame() {
  const size_t gap = 4; // Spaces between end of text and the repeated start
  size_t nameLen = strlen(formattedName);
  size_t cycleLen = nameLen + gap;

  char window[LCD_COLUMNS + 1];
  for (uint8_t col = 0; col < LCD_COLUMNS; col++) {
    size_t idx = (scrollOffset + col) % cycleLen;
    if (idx < nameLen) {
      window[col] = formattedName[idx];
    } else {
      window[col] = ' ';
    }
  }
  window[LCD_COLUMNS] = '\0';

  lcd.setCursor(0, 1);
  lcd.print(window);
}

// ======================================
// MAIN PROJECT FUNCTIONS
// ======================================

// Displays "Happy Birthday!" on row 0 and the person's name on row 1.
// Short names are centered; long names scroll smoothly without overflowing.
void displayBirthdayGreeting() {
  if (!lcdDetected) {
    return;
  }

  printCenteredLine(0, "Happy Birthday!");

  size_t nameLen = strlen(formattedName);
  if (nameLen <= LCD_COLUMNS) {
    printCenteredLine(1, formattedName);
  } else {
    renderScrollingNameFrame();
    lastScrollStepMs = millis();
  }
}

// Plays a single musical note on the passive buzzer with a brief pause after it.
void playNote(int frequency, unsigned long durationMs) {
  if (frequency > 0) {
    tone(BUZZER_PIN, (unsigned int)frequency, durationMs);
  }

  // Wait for the note duration plus a short 30% gap so repeated notes sound distinct.
  unsigned long pauseMs = (durationMs * 13UL) / 10UL;
  delay(pauseMs);
  noTone(BUZZER_PIN);
}

// Plays the complete Happy Birthday melody using playNote().
void playBirthdayMelody() {
  // Duration of a whole note in milliseconds at the configured BPM (4/4 time).
  unsigned long wholeNoteMs = (60000UL * 4UL) / (unsigned long)MELODY_TEMPO_BPM;

  for (int i = 0; i < MELODY_LENGTH; i++) {
    unsigned long noteDurationMs = wholeNoteMs / (unsigned long)MELODY_DURATIONS[i];
    playNote(MELODY_NOTES[i], noteDurationMs);
  }
}

// ======================================
// ARDUINO SETUP & LOOP
// ======================================

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  prepareFormattedName();

  // Initialize I2C on the ESP32 pins defined in include/pin.h and verify the LCD responds.
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  lcdDetected = checkLcdAddress(LCD_ADDRESS);

  if (lcdDetected) {
    lcd.init();
    lcd.backlight();
    Serial.print("LCD detected at I2C address 0x");
    Serial.println(LCD_ADDRESS, HEX);
  } else {
    Serial.print("Warning: No LCD found at I2C address 0x");
    Serial.println(LCD_ADDRESS, HEX);
    Serial.println("Check SDA/SCL wiring, or try changing LCD_ADDRESS to 0x3F in include/pin.h.");
  }

  displayWelcomeMessage();
  displayBirthdayGreeting();
}

void loop() {
  unsigned long now = millis();

  // Scroll long names smoothly while waiting between melodies.
  if (lcdDetected && strlen(formattedName) > LCD_COLUMNS) {
    if (now - lastScrollStepMs >= SCROLL_INTERVAL_MS) {
      size_t cycleLen = strlen(formattedName) + 4;
      scrollOffset = (scrollOffset + 1) % cycleLen;
      renderScrollingNameFrame();
      lastScrollStepMs = now;
    }
  }

  // Play the melody right away on the first pass, then repeat at REPEAT_INTERVAL_MS.
  if (firstRun || (now - lastMelodyEndMs >= REPEAT_INTERVAL_MS)) {
    firstRun = false;
    scrollOffset = 0;
    displayBirthdayGreeting();
    playBirthdayMelody();
    lastMelodyEndMs = millis();
  }
}
