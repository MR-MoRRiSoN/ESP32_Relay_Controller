#include <SPI.h>
#include <SD.h>
#include "config.h"
#include "RelayManager.h"
#include "AccessControl.h"
#include "BalanceChecker.h"
#include "SimManager.h"
#include "SignalManager.h"
#include "LedManager.h"
#include "SerialCommands.h"

// ============================================
// GLOBAL STATE
// ============================================
bool relayState   = false;
bool sdReady      = false;
bool setupComplete = false;

bool isReconnecting    = false;
unsigned long lastSIMCheck    = 0;
unsigned long lastHealthCheck = 0;
unsigned long lastBlinkTime   = 0;
bool blinkState = false;
unsigned long noSignalBlinkTime  = 0;
bool noSignalBlinkState = false;
bool signalDisplayMode  = false;
unsigned long signalDisplayStart = 0;

SemaphoreHandle_t sdMutex = NULL;
TaskHandle_t ButtonTaskHandle = NULL;

extern bool isSendingSMS;

// ============================================
// BUTTON TASK (FreeRTOS - Core 0)
// ============================================
void buttonTask(void *parameter) {
  bool lastState = HIGH;
  bool currentState;
  unsigned long lastDebounceTime = 0;
  unsigned long pressStartTime = 0;
  bool longPressTriggered = false;
  bool isPressed = false;

  while (true) {
    currentState = digitalRead(BUTTON_PIN);

    if (currentState != lastState) lastDebounceTime = millis();

    if ((millis() - lastDebounceTime) > BUTTON_DEBOUNCE_MS) {
      if (currentState == LOW && !isPressed) {
        isPressed = true;
        longPressTriggered = false;
        pressStartTime = millis();
      }

      if (isPressed && !longPressTriggered) {
        if (millis() - pressStartTime >= BUTTON_LONG_PRESS_MS) {
          longPressTriggered = true;
          showSignalQualityAnimated();
        }
      }

      if (currentState == HIGH && isPressed) {
        isPressed = false;
        if (!longPressTriggered) toggleRelay(!relayState);
      }
    }

    lastState = currentState;
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("\n========================================");
  Serial.println("  ESP32 Relay Controller");
  Serial.println("  SMS + Call + SD + SIM800L");
  Serial.println("========================================\n");

  sdMutex = xSemaphoreCreateMutex();

  pinMode(LED_RED,    OUTPUT); digitalWrite(LED_RED,    LOW);
  pinMode(LED_YELLOW, OUTPUT); digitalWrite(LED_YELLOW, LOW);
  pinMode(LED_GREEN,  OUTPUT); digitalWrite(LED_GREEN,  LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN,  OUTPUT); digitalWrite(RELAY_PIN,  LOW);

  digitalWrite(LED_YELLOW, HIGH);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS)) {
    Serial.println("SD card failed!");
    sdReady = false;
  } else {
    Serial.println("SD card OK!");
    sdReady = true;
    loadRelayState();
  }

  loadAccessList();
  loadBalanceCode();

  sim.begin(SIM_BAUD_RATE, SERIAL_8N1, SIM_RX, SIM_TX);
  delay(1000);

  setupComplete = true;
  digitalWrite(LED_YELLOW, LOW);
  updateStatusLEDs();

  xTaskCreatePinnedToCore(buttonTask, "ButtonTask", 4096, NULL, 1, &ButtonTaskHandle, 0);

  Serial.println("System ready! Button on Core 0. SIM initializing in background.");
  printHelp();
}

// ============================================
// LOOP
// ============================================
void loop() {
  if (!simInitialized) initializeSIMBackground();

  if (simReady) {
    checkSIMConnection();
    performHealthCheck();
  }

  if (isReconnecting) handleReconnectBlink();

  if (!hasSignal && !isReconnecting && !signalDisplayMode && simReady)
    handleNoSignalBlink();

  if (signalDisplayMode && (millis() - signalDisplayStart >= SIGNAL_DISPLAY_TIME)) {
    signalDisplayMode = false;
    updateStatusLEDs();
  }

  if (waitingForUSSD && (millis() - ussdRequestTime > USSD_RESPONSE_TIMEOUT)) {
    waitingForUSSD = false;
  }

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    processSerialCommand(cmd);
  }

  if (simReady && sim.available()) {
    String data = sim.readString();
    data.trim();

    if (data.length() > 0) {
      if      (data.indexOf("+CMT:")  >= 0) handleSMS(data);
      else if (data.indexOf("+CLIP:") >= 0) handleCall(data);
      else if (data.indexOf("+CUSD:") >= 0) handleUSSDResponse(data);
    }
  }

  if (!isReconnecting && !signalDisplayMode && !isSendingSMS)
    updateStatusLEDs();

  static unsigned long lastBufferClear = 0;
  if (millis() - lastBufferClear > 5000) {
    if (sim.available() > 512) clearBuffer();
    lastBufferClear = millis();
  }

  vTaskDelay(1);
}
