#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include "pin.h"

// ======================================
// DEFAULT BIRTHDAY PERSON NAME
// ======================================
// This name is used when no custom name has been saved via the Web Flasher
// or Serial Monitor yet. You can change it here before building from source.

const char DEFAULT_BIRTHDAY_NAME[] = "ASHISH";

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
Preferences preferences;

bool lcdDetected = false;
bool firstRun = true;
bool playRequested = false;
unsigned long lastMelodyEndMs = 0;
unsigned long lastScrollStepMs = 0;
size_t scrollOffset = 0;

// Active name saved in ESP32 NVS (without trailing '!')
const size_t MAX_NAME_BUFFER = 64;
char activePersonName[MAX_NAME_BUFFER];
// Buffer holding the formatted name line (for example: "ASHISH!")
char formattedName[MAX_NAME_BUFFER];

// Buffer for incoming Serial commands (e.g., "NAME:PRIYA")
const size_t SERIAL_CMD_BUFFER_SIZE = 96;
char serialCmdBuffer[SERIAL_CMD_BUFFER_SIZE];
size_t serialCmdLen = 0;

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

// Copies a name safely into activePersonName and builds formattedName.
void setFormattedNameFrom(const char* name) {
  size_t nameLen = strlen(name);
  if (nameLen > MAX_NAME_BUFFER - 2) {
    nameLen = MAX_NAME_BUFFER - 2;
  }

  memcpy(activePersonName, name, nameLen);
  activePersonName[nameLen] = '\0';

  if (nameLen == 0) {
    strncpy(formattedName, "Have a nice day!", MAX_NAME_BUFFER - 1);
    formattedName[MAX_NAME_BUFFER - 1] = '\0';
    return;
  }

  // Reserve 1 byte for '!' and 1 byte for the null terminator '\0'.
  memcpy(formattedName, activePersonName, nameLen);
  formattedName[nameLen] = '!';
  formattedName[nameLen + 1] = '\0';
}

// Loads the saved birthday person's name from ESP32 NVS storage.
// Falls back to DEFAULT_BIRTHDAY_NAME if no custom name has been saved yet.
void loadSavedName() {
  preferences.begin("birthday", true);
  if (preferences.isKey("name")) {
    char stored[MAX_NAME_BUFFER];
    size_t got = preferences.getString("name", stored, MAX_NAME_BUFFER);
    if (got > 0) {
      setFormattedNameFrom(stored);
    } else {
      setFormattedNameFrom(DEFAULT_BIRTHDAY_NAME);
    }
  } else {
    setFormattedNameFrom(DEFAULT_BIRTHDAY_NAME);
  }
  preferences.end();
}

// Persists a new birthday person's name in ESP32 NVS storage.
void saveNameToStorage(const char* newName) {
  setFormattedNameFrom(newName);
  preferences.begin("birthday", false);
  preferences.putString("name", activePersonName);
  preferences.end();
}

// Clears the custom name from NVS and restores DEFAULT_BIRTHDAY_NAME.
void resetSavedName() {
  preferences.begin("birthday", false);
  preferences.remove("name");
  preferences.end();
  setFormattedNameFrom(DEFAULT_BIRTHDAY_NAME);
}

// Trims leading and trailing ASCII whitespace in place.
void trimWhitespace(char* text) {
  size_t len = strlen(text);
  while (len > 0 && (text[len - 1] == ' ' || text[len - 1] == '\t' ||
                     text[len - 1] == '\r' || text[len - 1] == '\n')) {
    text[--len] = '\0';
  }

  size_t start = 0;
  while (text[start] == ' ' || text[start] == '\t') {
    start++;
  }
  if (start > 0) {
    memmove(text, text + start, strlen(text + start) + 1);
  }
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

// Processes a complete command line received over USB Serial.
void processSerialCommand(char* cmd) {
  trimWhitespace(cmd);
  if (cmd[0] == '\0') {
    return;
  }

  if (strncmp(cmd, "NAME:", 5) == 0) {
    char* newName = cmd + 5;
    trimWhitespace(newName);

    if (newName[0] == '\0') {
      Serial.println("ERR:EMPTY_NAME");
      return;
    }

    saveNameToStorage(newName);
    scrollOffset = 0;
    displayBirthdayGreeting();
    Serial.print("OK:NAME:");
    Serial.println(activePersonName);
  } else if (strcmp(cmd, "GETNAME") == 0) {
    Serial.print("NAME:");
    Serial.println(activePersonName);
  } else if (strcmp(cmd, "RESETNAME") == 0) {
    resetSavedName();
    scrollOffset = 0;
    displayBirthdayGreeting();
    Serial.print("OK:NAME:");
    Serial.println(activePersonName);
  } else if (strcmp(cmd, "PLAY") == 0) {
    playRequested = true;
    Serial.println("OK:PLAY");
  } else if (strcmp(cmd, "HELP") == 0) {
    Serial.println("Commands: NAME:<text> | GETNAME | RESETNAME | PLAY | HELP");
  } else {
    Serial.println("ERR:UNKNOWN_CMD");
  }
}

// Non-blocking Serial reader called in loop() and between notes.
void handleSerialCommands() {
  while (Serial.available() > 0) {
    char ch = (char)Serial.read();
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      serialCmdBuffer[serialCmdLen] = '\0';
      processSerialCommand(serialCmdBuffer);
      serialCmdLen = 0;
      continue;
    }
    if (serialCmdLen < SERIAL_CMD_BUFFER_SIZE - 1) {
      serialCmdBuffer[serialCmdLen++] = ch;
    }
  }
}

// Plays a single musical note on the passive buzzer with a brief pause after it.
void playNote(int frequency, unsigned long durationMs) {
  if (frequency > 0) {
    tone(BUZZER_PIN, (unsigned int)frequency, durationMs);
  }

  // Wait for the note duration plus a short 30% gap so repeated notes sound distinct.
  unsigned long pauseMs = (durationMs * 13UL) / 10UL;
  unsigned long startMs = millis();
  while (millis() - startMs < pauseMs) {
    handleSerialCommands();
    delay(10);
  }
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

  loadSavedName();
  Serial.print("NAME:");
  Serial.println(activePersonName);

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
  handleSerialCommands();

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

  // Play on startup, when requested via Serial, or every REPEAT_INTERVAL_MS.
  if (firstRun || playRequested || (now - lastMelodyEndMs >= REPEAT_INTERVAL_MS)) {
    firstRun = false;
    playRequested = false;
    scrollOffset = 0;
    displayBirthdayGreeting();
    playBirthdayMelody();
    lastMelodyEndMs = millis();
  }
}
