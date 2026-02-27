#include "RelayManager.h"
#include "LedManager.h"
#include <SD.h>

extern bool relayState;
extern bool sdReady;
extern SemaphoreHandle_t sdMutex;

void toggleRelay(bool state) {
  relayState = state;
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);
  Serial.println("Relay: " + String(state ? "ON" : "OFF"));
  saveRelayState();
  updateStatusLEDs();
}

void saveRelayState() {
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    File file = SD.open(RELAY_STATE_FILE, FILE_WRITE);
    if (file) {
      file.seek(0);
      file.println(relayState ? "ON" : "OFF");
      file.flush();
      file.close();
    }
    xSemaphoreGive(sdMutex);
  }
}

void loadRelayState() {
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    if (!SD.exists(RELAY_STATE_FILE)) {
      xSemaphoreGive(sdMutex);
      saveRelayState();
      return;
    }

    File file = SD.open(RELAY_STATE_FILE, FILE_READ);
    if (!file) {
      xSemaphoreGive(sdMutex);
      return;
    }

    String state = file.readStringUntil('\n');
    state.trim();
    file.close();

    relayState = (state == "ON");
    digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);
    Serial.println("Loaded relay state: " + state);

    xSemaphoreGive(sdMutex);
  }
}
