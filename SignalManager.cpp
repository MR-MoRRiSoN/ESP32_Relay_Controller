#include "SignalManager.h"
#include "SimManager.h"

extern bool simReady;
int lastSignalQuality = 0;
bool hasSignal = true;

void checkSignalQuality() {
  if (!simReady) {
    lastSignalQuality = 0;
    hasSignal = false;
    return;
  }

  clearBuffer();
  sim.println("AT+CSQ");
  delay(500);

  String response = waitForResponse(2000);

  int csqIndex = response.indexOf("+CSQ:");
  if (csqIndex >= 0) {
    int commaIndex = response.indexOf(',', csqIndex);
    if (commaIndex > 0) {
      String rssiStr = response.substring(csqIndex + 6, commaIndex);
      rssiStr.trim();
      int rssi = rssiStr.toInt();

      if (rssi == 99) {
        lastSignalQuality = 0;
        hasSignal = false;
        Serial.println("No signal!");
      } else {
        lastSignalQuality = rssi;
        hasSignal = true;
        Serial.print("Signal: "); Serial.print(rssi);
        Serial.print("/31 ("); Serial.print(getSignalBars()); Serial.println("/3 bars)");
      }
    }
  } else {
    hasSignal = false;
    lastSignalQuality = 0;
  }
}

int getSignalBars() {
  if (lastSignalQuality == 0)  return 0;
  if (lastSignalQuality <= 10) return 1;
  if (lastSignalQuality <= 20) return 2;
  return 3;
}
