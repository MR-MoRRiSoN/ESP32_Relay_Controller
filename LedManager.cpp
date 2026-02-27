#include "LedManager.h"
#include "SignalManager.h"

extern bool relayState;
extern bool sdReady;
extern bool simReady;
extern bool hasSignal;
extern bool isReconnecting;
extern bool signalDisplayMode;
extern bool isSendingSMS;
extern unsigned long lastBlinkTime;
extern bool blinkState;
extern unsigned long noSignalBlinkTime;
extern bool noSignalBlinkState;

void updateStatusLEDs() {
  if (isSendingSMS || signalDisplayMode || isReconnecting) return;

  digitalWrite(LED_RED, !sdReady ? HIGH : LOW);
  digitalWrite(LED_GREEN, relayState ? HIGH : LOW);

  if (hasSignal || !simReady) {
    digitalWrite(LED_YELLOW, LOW);
  }
}

void handleReconnectBlink() {
  if (millis() - lastBlinkTime >= RECONNECT_BLINK_INTERVAL) {
    lastBlinkTime = millis();
    blinkState = !blinkState;
    digitalWrite(LED_YELLOW, blinkState ? HIGH : LOW);
  }
}

void handleNoSignalBlink() {
  if (millis() - noSignalBlinkTime >= NO_SIGNAL_BLINK_INTERVAL) {
    noSignalBlinkTime = millis();
    noSignalBlinkState = !noSignalBlinkState;
    digitalWrite(LED_RED,    noSignalBlinkState ? HIGH : LOW);
    digitalWrite(LED_YELLOW, noSignalBlinkState ? HIGH : LOW);
  }
}

void blinkAllLEDsConfirmation() {
  Serial.println("Confirmation: Blinking all LEDs");

  bool wasSignalDisplay = signalDisplayMode;
  bool wasReconnecting  = isReconnecting;
  bool wasSending       = isSendingSMS;

  signalDisplayMode = true;
  isReconnecting    = false;
  isSendingSMS      = true;

  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_RED,    HIGH);
    digitalWrite(LED_YELLOW, HIGH);
    digitalWrite(LED_GREEN,  HIGH);
    vTaskDelay(150 / portTICK_PERIOD_MS);
    digitalWrite(LED_RED,    LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_GREEN,  LOW);
    vTaskDelay(150 / portTICK_PERIOD_MS);
  }

  signalDisplayMode = wasSignalDisplay;
  isReconnecting    = wasReconnecting;
  isSendingSMS      = wasSending;

  updateStatusLEDs();
  Serial.println("LED confirmation complete");
}

void testAllLEDs() {
  Serial.println("\nTesting all LEDs...");

  bool wasReconnecting  = isReconnecting;
  bool wasSignalDisplay = signalDisplayMode;
  isReconnecting    = false;
  signalDisplayMode = false;

  digitalWrite(LED_RED, LOW); digitalWrite(LED_YELLOW, LOW); digitalWrite(LED_GREEN, LOW);
  vTaskDelay(500 / portTICK_PERIOD_MS);

  Serial.println("Red ON");
  digitalWrite(LED_RED, HIGH); vTaskDelay(1000 / portTICK_PERIOD_MS);
  digitalWrite(LED_RED, LOW);  vTaskDelay(500  / portTICK_PERIOD_MS);

  Serial.println("Yellow ON");
  digitalWrite(LED_YELLOW, HIGH); vTaskDelay(1000 / portTICK_PERIOD_MS);
  digitalWrite(LED_YELLOW, LOW);  vTaskDelay(500  / portTICK_PERIOD_MS);

  Serial.println("Green ON");
  digitalWrite(LED_GREEN, HIGH); vTaskDelay(1000 / portTICK_PERIOD_MS);
  digitalWrite(LED_GREEN, LOW);  vTaskDelay(500  / portTICK_PERIOD_MS);

  Serial.println("All LEDs BLINK");
  for (int i = 0; i < 6; i++) {
    digitalWrite(LED_RED, HIGH); digitalWrite(LED_YELLOW, HIGH); digitalWrite(LED_GREEN, HIGH);
    vTaskDelay(300 / portTICK_PERIOD_MS);
    digitalWrite(LED_RED, LOW);  digitalWrite(LED_YELLOW, LOW);  digitalWrite(LED_GREEN, LOW);
    vTaskDelay(300 / portTICK_PERIOD_MS);
  }

  Serial.println("LED test complete!");
  isReconnecting    = wasReconnecting;
  signalDisplayMode = wasSignalDisplay;
  updateStatusLEDs();
}

void showSignalQualityAnimated() {
  checkSignalQuality();

  signalDisplayMode = true;
  extern unsigned long signalDisplayStart;
  signalDisplayStart = millis();

  digitalWrite(LED_RED, LOW); digitalWrite(LED_YELLOW, LOW); digitalWrite(LED_GREEN, LOW);
  vTaskDelay(300 / portTICK_PERIOD_MS);

  int bars = getSignalBars();

  Serial.print("\nSignal: "); Serial.print(bars); Serial.println("/3 bars");
  Serial.print("RSSI: "); Serial.print(lastSignalQuality);
  Serial.print("/31 ("); Serial.print(map(lastSignalQuality, 0, 31, 0, 100)); Serial.println("%)");

  for (int i = 0; i < SIGNAL_BLINK_COUNT; i++) {
    if (bars >= 1) digitalWrite(LED_RED,    HIGH);
    if (bars >= 2) digitalWrite(LED_YELLOW, HIGH);
    if (bars >= 3) digitalWrite(LED_GREEN,  HIGH);
    vTaskDelay(SIGNAL_BLINK_SPEED / portTICK_PERIOD_MS);
    digitalWrite(LED_RED, LOW); digitalWrite(LED_YELLOW, LOW); digitalWrite(LED_GREEN, LOW);
    vTaskDelay(SIGNAL_BLINK_SPEED / portTICK_PERIOD_MS);
  }

  if (bars >= 1) digitalWrite(LED_RED,    HIGH);
  if (bars >= 2) digitalWrite(LED_YELLOW, HIGH);
  if (bars >= 3) digitalWrite(LED_GREEN,  HIGH);
  if (bars == 0) Serial.println("No signal!");

  Serial.println("(Display for 3 seconds)");
}
