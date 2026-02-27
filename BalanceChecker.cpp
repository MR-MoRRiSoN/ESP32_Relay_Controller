#include "BalanceChecker.h"
#include "SimManager.h"
#include <SD.h>
#include <SPI.h>

extern bool sdReady;
extern bool simReady;
extern SemaphoreHandle_t sdMutex;

String balanceCode    = "";
String lastBalanceText = "";
bool waitingForUSSD   = false;
unsigned long ussdRequestTime = 0;

void loadBalanceCode() {
  Serial.println("\nLoading balance code...");
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    if (!SD.exists(BALANCE_CODE_FILE)) {
      Serial.println("No balance code found");
      balanceCode = "";
      xSemaphoreGive(sdMutex);
      return;
    }

    File file = SD.open(BALANCE_CODE_FILE, FILE_READ);
    if (!file) { xSemaphoreGive(sdMutex); return; }

    balanceCode = file.readStringUntil('\n');
    balanceCode.trim();
    file.close();
    Serial.println("Balance code: " + balanceCode);

    if (SD.exists(BALANCE_TEXT_FILE)) {
      File txtFile = SD.open(BALANCE_TEXT_FILE, FILE_READ);
      if (txtFile) {
        lastBalanceText = txtFile.readStringUntil('\n');
        lastBalanceText.trim();
        txtFile.close();
      }
    }

    xSemaphoreGive(sdMutex);
  }
}

void saveBalanceCode(String code) {
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    SD.end(); delay(100);
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    if (!SD.begin(SD_CS)) { xSemaphoreGive(sdMutex); return; }

    if (SD.exists(BALANCE_CODE_FILE)) SD.remove(BALANCE_CODE_FILE);

    File file = SD.open(BALANCE_CODE_FILE, FILE_WRITE);
    if (!file) { xSemaphoreGive(sdMutex); return; }

    file.println(code); file.flush(); file.close();
    balanceCode = code;
    Serial.println("Balance code saved: " + code);
    xSemaphoreGive(sdMutex);
  }
}

void saveBalanceText(String text) {
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    if (SD.exists(BALANCE_TEXT_FILE)) SD.remove(BALANCE_TEXT_FILE);

    File file = SD.open(BALANCE_TEXT_FILE, FILE_WRITE);
    if (!file) { xSemaphoreGive(sdMutex); return; }

    file.println(text); file.flush(); file.close();
    lastBalanceText = text;
    Serial.println("Balance text saved: " + text);
    xSemaphoreGive(sdMutex);
  }
}

String checkBalance() {
  if (!simReady) return "ERROR: SIM not ready";
  if (balanceCode == "") return "ERROR: No balance code";

  Serial.println("\nChecking balance: " + balanceCode);
  clearBuffer();
  waitingForUSSD   = true;
  ussdRequestTime  = millis();

  sim.print("AT+CUSD=1,\"");
  sim.print(balanceCode);
  sim.println("\"");

  unsigned long start = millis();
  String response = "";

  while (millis() - start < USSD_RESPONSE_TIMEOUT) {
    while (sim.available()) response += (char)sim.read();
    if (response.indexOf("+CUSD:") >= 0) {
      delay(2000);
      while (sim.available()) response += (char)sim.read();
      break;
    }
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }

  waitingForUSSD = false;

  if (response.length() == 0) return "No response";

  String cleanResponse = response;
  cleanResponse.replace("AT+CUSD=1,\"" + balanceCode + "\"", "");
  cleanResponse.replace("OK", "");
  cleanResponse.trim();

  if (cleanResponse.length() > 0) {
    saveBalanceText(cleanResponse);
    return cleanResponse;
  }

  return "No data";
}

void handleUSSDResponse(String data) {
  Serial.println("\nUSSD Response received");
  if (!waitingForUSSD) return;

  String cleanResponse = data;
  cleanResponse.trim();

  if (cleanResponse.length() > 0) {
    saveBalanceText(cleanResponse);
    waitingForUSSD = false;
  }
}

String getBalanceInfo() {
  String info = "";
  info += (balanceCode != "") ? "Balance Code: " + balanceCode + "\n" : "Balance Code: Not set\n";
  info += (lastBalanceText != "") ? "Balance Text:\n" + lastBalanceText : "Balance Text: No data";
  return info;
}
