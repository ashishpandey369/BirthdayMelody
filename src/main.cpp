#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>
#include "pin.h"

// ======================================
// DEFAULT BIRTHDAY PERSON NAME & VERSION
// ======================================
// Kept blank by default so every user sets a name via the Web Flasher,
// Wi-Fi portal (http://192.168.4.1), or Serial Monitor (NAME:<your name>).

const char DEFAULT_BIRTHDAY_NAME[] = "";
const char FIRMWARE_VERSION[] = "1.2.0";

// ======================================
// WI-FI HOTSPOT SETTINGS (FOR CONTROL & OTA)
// ======================================
// Connect your phone or PC to this Wi-Fi network, then open: http://192.168.4.1

const char AP_SSID[] = "BirthdayMelody-Setup";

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
// BUILT-IN WI-FI CONTROL & OTA WEB PAGE
// ======================================

const char PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>BirthdayMelody — Wi-Fi &amp; OTA</title>
  <style>
    * { box-sizing: border-box; }
    body { margin: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: #0f172a; color: #e2e8f0; padding: 18px 14px 40px; }
    main { max-width: 540px; margin: 0 auto; }
    h1 { margin: 0 0 6px; font-size: 1.65rem; text-align: center; }
    .sub { margin: 0 0 18px; color: #94a3b8; text-align: center; font-size: 0.92rem; }
    .card { background: #1e293b; border: 1px solid #334155; border-radius: 12px; padding: 18px; margin-bottom: 14px; }
    .card h2 { margin: 0 0 10px; font-size: 1.08rem; }
    .status-bar { display: flex; align-items: center; justify-content: space-between; gap: 10px; flex-wrap: wrap; }
    .badge { display: inline-flex; align-items: center; gap: 7px; font-weight: 700; font-size: 0.92rem; padding: 5px 11px; border-radius: 999px; background: #0f172a; }
    .dot { width: 10px; height: 10px; border-radius: 50%; background: #ef4444; }
    .badge.online .dot { background: #22c55e; box-shadow: 0 0 8px #22c55e; }
    .badge.online { color: #86efac; }
    .badge.offline { color: #fca5a5; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-top: 12px; font-size: 0.86rem; }
    .stat { background: #0f172a; border-radius: 8px; padding: 8px 10px; }
    .stat span { display: block; color: #94a3b8; font-size: 0.76rem; }
    .row { display: flex; gap: 8px; flex-wrap: wrap; margin-top: 10px; }
    input[type="text"], input[type="file"] { flex: 1 1 200px; padding: 10px; border-radius: 8px; border: 1px solid #334155; background: #0f172a; color: #e2e8f0; font-size: 0.96rem; }
    button { padding: 10px 15px; border-radius: 8px; border: 1px solid transparent; font-weight: 600; font-size: 0.92rem; cursor: pointer; }
    .btn-primary { background: #3b82f6; color: #fff; }
    .btn-secondary { background: transparent; color: #e2e8f0; border-color: #475569; }
    button:disabled { opacity: 0.5; cursor: not-allowed; }
    .msg { margin-top: 10px; font-size: 0.88rem; color: #94a3b8; min-height: 1.2em; }
    .msg.ok { color: #4ade80; }
    .msg.err { color: #f87171; }
    .progress-wrap { margin-top: 10px; background: #0f172a; border-radius: 999px; height: 12px; overflow: hidden; display: none; }
    .progress-bar { height: 100%; width: 0%; background: #3b82f6; transition: width 0.2s ease; }
  </style>
</head>
<body>
  <main>
    <h1>BirthdayMelody</h1>
    <p class="sub">Wireless ESP32 Control &amp; OTA Firmware Update</p>

    <section class="card">
      <div class="status-bar">
        <span id="onlineBadge" class="badge offline"><span class="dot"></span><span id="onlineText">Checking...</span></span>
        <span id="verText" style="color:#94a3b8;font-size:0.86rem;">v--</span>
      </div>
      <div class="grid">
        <div class="stat"><span>Current Name</span><strong id="curName">--</strong></div>
        <div class="stat"><span>LCD Screen</span><strong id="lcdState">--</strong></div>
        <div class="stat"><span>Uptime</span><strong id="uptime">--</strong></div>
        <div class="stat"><span>Wi-Fi Devices</span><strong id="clients">--</strong></div>
      </div>
    </section>

    <section class="card">
      <h2>Personalize Birthday Name</h2>
      <div class="row">
        <input id="nameInput" type="text" maxlength="62" placeholder="Enter name (e.g. PRIYA)" />
        <button id="saveBtn" class="btn-primary" type="button">Save Name</button>
      </div>
      <div class="row">
        <button id="playBtn" class="btn-secondary" type="button">Play Melody Now</button>
        <button id="resetBtn" class="btn-secondary" type="button">Clear Name</button>
      </div>
      <div id="ctrlMsg" class="msg"></div>
    </section>

    <section class="card">
      <h2>OTA Firmware Update (.bin)</h2>
      <p style="margin:0;color:#94a3b8;font-size:0.86rem;">Select the app-only <code>firmware.bin</code> file and upload wirelessly. Do not power off during update.</p>
      <div class="row">
        <input id="fwFile" type="file" accept=".bin" />
        <button id="otaBtn" class="btn-primary" type="button">Upload &amp; Update</button>
      </div>
      <div id="progWrap" class="progress-wrap"><div id="progBar" class="progress-bar"></div></div>
      <div id="otaMsg" class="msg"></div>
    </section>
  </main>

  <script>
    const onlineBadge = document.getElementById("onlineBadge");
    const onlineText = document.getElementById("onlineText");
    const verText = document.getElementById("verText");
    const curName = document.getElementById("curName");
    const lcdState = document.getElementById("lcdState");
    const uptimeEl = document.getElementById("uptime");
    const clientsEl = document.getElementById("clients");
    const nameInput = document.getElementById("nameInput");
    const ctrlMsg = document.getElementById("ctrlMsg");
    const otaMsg = document.getElementById("otaMsg");
    const progWrap = document.getElementById("progWrap");
    const progBar = document.getElementById("progBar");
    let firstLoad = true;

    function fmtUptime(s) {
      const m = Math.floor(s / 60);
      const sec = s % 60;
      const h = Math.floor(m / 60);
      if (h > 0) return h + "h " + (m % 60) + "m";
      return m > 0 ? m + "m " + sec + "s" : sec + "s";
    }

    function setMsg(el, text, cls) {
      el.textContent = text;
      el.className = cls ? "msg " + cls : "msg";
    }

    async function pollStatus() {
      try {
        const res = await fetch("/api/status", { cache: "no-store" });
        if (!res.ok) throw new Error("HTTP " + res.status);
        const d = await res.json();
        onlineBadge.className = "badge online";
        onlineText.textContent = "ESP32 Online";
        verText.textContent = "v" + d.version;
        curName.textContent = d.name || "(Not set yet)";
        lcdState.textContent = d.lcdDetected ? ("OK (" + d.lcdAddress + ")") : "Not found";
        uptimeEl.textContent = fmtUptime(d.uptimeSec);
        clientsEl.textContent = String(d.clients);
        if (firstLoad && d.name) {
          nameInput.value = d.name;
          firstLoad = false;
        }
      } catch (e) {
        onlineBadge.className = "badge offline";
        onlineText.textContent = "ESP32 Offline";
      }
    }

    document.getElementById("saveBtn").addEventListener("click", async () => {
      const name = nameInput.value.trim();
      if (!name) { setMsg(ctrlMsg, "Please enter a name.", "err"); return; }
      try {
        const res = await fetch("/api/name", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body: "name=" + encodeURIComponent(name)
        });
        const d = await res.json();
        if (!res.ok) throw new Error(d.error || "Failed");
        setMsg(ctrlMsg, "Saved! Now displaying: " + d.name + "!", "ok");
        pollStatus();
      } catch (e) {
        setMsg(ctrlMsg, "Error: " + e.message, "err");
      }
    });

    document.getElementById("playBtn").addEventListener("click", async () => {
      try {
        await fetch("/api/play", { method: "POST" });
        setMsg(ctrlMsg, "Playing Happy Birthday melody!", "ok");
      } catch (e) {
        setMsg(ctrlMsg, "ESP32 is offline.", "err");
      }
    });

    document.getElementById("resetBtn").addEventListener("click", async () => {
      try {
        const res = await fetch("/api/reset", { method: "POST" });
        const d = await res.json();
        nameInput.value = d.name || "";
        setMsg(ctrlMsg, d.name ? ("Name updated: " + d.name) : "Name cleared. Enter a new name above.", "ok");
        pollStatus();
      } catch (e) {
        setMsg(ctrlMsg, "ESP32 is offline.", "err");
      }
    });

    document.getElementById("otaBtn").addEventListener("click", () => {
      const fileInput = document.getElementById("fwFile");
      if (!fileInput.files.length) {
        setMsg(otaMsg, "Please choose a firmware.bin file first.", "err");
        return;
      }
      const file = fileInput.files[0];
      const form = new FormData();
      form.append("update", file, file.name);
      const xhr = new XMLHttpRequest();
      const otaBtn = document.getElementById("otaBtn");
      otaBtn.disabled = true;
      progWrap.style.display = "block";
      progBar.style.width = "0%";
      setMsg(otaMsg, "Uploading firmware...", "");

      xhr.upload.onprogress = (ev) => {
        if (ev.lengthComputable) {
          const pct = Math.round((ev.loaded / ev.total) * 100);
          progBar.style.width = pct + "%";
          setMsg(otaMsg, "Uploading... " + pct + "%", "");
        }
      };
      xhr.onload = () => {
        otaBtn.disabled = false;
        if (xhr.status === 200) {
          progBar.style.width = "100%";
          setMsg(otaMsg, "Update successful! ESP32 is rebooting...", "ok");
          onlineBadge.className = "badge offline";
          onlineText.textContent = "Rebooting...";
          setTimeout(pollStatus, 4000);
        } else {
          setMsg(otaMsg, "Update failed: " + xhr.responseText, "err");
        }
      };
      xhr.onerror = () => {
        otaBtn.disabled = false;
        setMsg(otaMsg, "Connection lost during upload.", "err");
      };
      xhr.open("POST", "/update", true);
      xhr.send(form);
    });

    pollStatus();
    setInterval(pollStatus, 3000);
  </script>
</body>
</html>
)rawliteral";

// ======================================
// GLOBAL OBJECTS & STATE
// ======================================

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
Preferences preferences;
WebServer server(80);

bool lcdDetected = false;
bool firstRun = true;
bool playRequested = false;
bool otaInProgress = false;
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

// Escapes a string safely for JSON output.
void appendJsonEscaped(char* dst, size_t dstSize, const char* src) {
  size_t j = 0;
  for (size_t i = 0; src[i] != '\0' && j + 2 < dstSize; i++) {
    char c = src[i];
    if (c == '\\' || c == '"') {
      dst[j++] = '\\';
      dst[j++] = c;
    } else if ((unsigned char)c >= 0x20) {
      dst[j++] = c;
    }
  }
  dst[j] = '\0';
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
    strncpy(formattedName, "Set your name!", MAX_NAME_BUFFER - 1);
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

// ======================================
// WI-FI CONTROL & OTA WEB SERVER
// ======================================

void sendStatusJson() {
  char escapedName[MAX_NAME_BUFFER * 2];
  appendJsonEscaped(escapedName, sizeof(escapedName), activePersonName);

  char addrStr[8];
  snprintf(addrStr, sizeof(addrStr), "0x%02X", LCD_ADDRESS);

  char json[320];
  snprintf(
      json,
      sizeof(json),
      "{\"online\":true,\"version\":\"%s\",\"name\":\"%s\",\"lcdDetected\":%s,\"lcdAddress\":\"%s\",\"uptimeSec\":%lu,\"clients\":%d,\"freeHeap\":%lu}",
      FIRMWARE_VERSION,
      escapedName,
      lcdDetected ? "true" : "false",
      addrStr,
      millis() / 1000UL,
      (int)WiFi.softAPgetStationNum(),
      (unsigned long)ESP.getFreeHeap());

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", PORTAL_HTML);
  });

  server.on("/api/status", HTTP_GET, sendStatusJson);

  server.on("/api/name", HTTP_POST, []() {
    if (!server.hasArg("name")) {
      server.send(400, "application/json", "{\"error\":\"Missing name\"}");
      return;
    }
    char buf[MAX_NAME_BUFFER];
    strncpy(buf, server.arg("name").c_str(), MAX_NAME_BUFFER - 1);
    buf[MAX_NAME_BUFFER - 1] = '\0';
    trimWhitespace(buf);

    if (buf[0] == '\0') {
      server.send(400, "application/json", "{\"error\":\"Name cannot be empty\"}");
      return;
    }

    saveNameToStorage(buf);
    scrollOffset = 0;
    displayBirthdayGreeting();

    char escapedName[MAX_NAME_BUFFER * 2];
    appendJsonEscaped(escapedName, sizeof(escapedName), activePersonName);
    char resp[192];
    snprintf(resp, sizeof(resp), "{\"ok\":true,\"name\":\"%s\"}", escapedName);
    server.send(200, "application/json", resp);
  });

  server.on("/api/play", HTTP_POST, []() {
    playRequested = true;
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/reset", HTTP_POST, []() {
    resetSavedName();
    scrollOffset = 0;
    displayBirthdayGreeting();

    char escapedName[MAX_NAME_BUFFER * 2];
    appendJsonEscaped(escapedName, sizeof(escapedName), activePersonName);
    char resp[192];
    snprintf(resp, sizeof(resp), "{\"ok\":true,\"name\":\"%s\"}", escapedName);
    server.send(200, "application/json", resp);
  });

  // OTA firmware upload endpoint
  server.on(
      "/update",
      HTTP_POST,
      []() {
        bool failed = Update.hasError();
        otaInProgress = false;
        server.sendHeader("Connection", "close");
        if (failed) {
          server.send(500, "text/plain", "Update failed. Check firmware.bin file.");
          displayBirthdayGreeting();
        } else {
          server.send(200, "text/plain", "OK");
          delay(500);
          ESP.restart();
        }
      },
      []() {
        HTTPUpload& upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
          otaInProgress = true;
          noTone(BUZZER_PIN);
          if (lcdDetected) {
            lcd.clear();
            printCenteredLine(0, "Updating...");
            printCenteredLine(1, "Please wait");
          }
          Serial.print("OTA Start: ");
          Serial.println(upload.filename.c_str());
          if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
          }
        } else if (upload.status == UPLOAD_FILE_WRITE) {
          if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
          }
        } else if (upload.status == UPLOAD_FILE_END) {
          if (Update.end(true)) {
            Serial.print("OTA Success, bytes: ");
            Serial.println((unsigned long)upload.totalSize);
          } else {
            Update.printError(Serial);
          }
        }
      });

  server.begin();
}

void setupWiFiPortal() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  IPAddress ip = WiFi.softAPIP();
  Serial.print("Wi-Fi Portal SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Open in browser: http://");
  Serial.println(ip.toString().c_str());
  setupWebServer();
}

// Plays a single musical note on the passive buzzer with a brief pause after it.
void playNote(int frequency, unsigned long durationMs) {
  if (otaInProgress) {
    noTone(BUZZER_PIN);
    return;
  }

  if (frequency > 0) {
    tone(BUZZER_PIN, (unsigned int)frequency, durationMs);
  }

  // Wait for the note duration plus a short 30% gap so repeated notes sound distinct.
  unsigned long pauseMs = (durationMs * 13UL) / 10UL;
  unsigned long startMs = millis();
  while (millis() - startMs < pauseMs) {
    handleSerialCommands();
    server.handleClient();
    if (otaInProgress) {
      noTone(BUZZER_PIN);
      return;
    }
    delay(10);
  }
  noTone(BUZZER_PIN);
}

// Plays the complete Happy Birthday melody using playNote().
void playBirthdayMelody() {
  // Duration of a whole note in milliseconds at the configured BPM (4/4 time).
  unsigned long wholeNoteMs = (60000UL * 4UL) / (unsigned long)MELODY_TEMPO_BPM;

  for (int i = 0; i < MELODY_LENGTH; i++) {
    if (otaInProgress) {
      noTone(BUZZER_PIN);
      return;
    }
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

  setupWiFiPortal();
  displayWelcomeMessage();
  displayBirthdayGreeting();
}

void loop() {
  handleSerialCommands();
  server.handleClient();

  if (otaInProgress) {
    return;
  }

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

  // Play on startup, when requested via Wi-Fi/Serial, or every REPEAT_INTERVAL_MS.
  if (firstRun || playRequested || (now - lastMelodyEndMs >= REPEAT_INTERVAL_MS)) {
    firstRun = false;
    playRequested = false;
    scrollOffset = 0;
    displayBirthdayGreeting();
    playBirthdayMelody();
    lastMelodyEndMs = millis();
  }
}
