#include "SimManager.h"
#include "AccessControl.h"
#include "RelayManager.h"
#include "LedManager.h"
#include "SignalManager.h"
#include "BalanceChecker.h"

HardwareSerial sim(1);

bool simReady          = false;
bool simInitialized    = false;
bool networkRegistered = false;
bool smsCallConfigOK   = false;
bool isSendingSMS      = false;

extern bool relayState;
extern bool sdReady;
extern bool isReconnecting;
extern unsigned long lastSIMCheck;
extern unsigned long lastHealthCheck;
extern unsigned long lastBlinkTime;
extern bool blinkState;

// ============================================
// BACKGROUND SIM INITIALIZATION
// ============================================
void initializeSIMBackground() {
  static unsigned long lastAttempt = 0;
  static int step = 0;
  static int attempts = 0;

  if (millis() - lastAttempt < 1000) return;
  lastAttempt = millis();

  switch (step) {
    case 0:
      Serial.println("\n=== BACKGROUND SIM INIT ===");
      clearBuffer(); sim.println("AT");
      step = 1; attempts = 0;
      break;
    case 1: {
      String r = waitForResponse(500);
      if (r.indexOf("OK") >= 0) { simReady = true; Serial.println("Basic comm OK"); step = 2; }
      else if (++attempts > 10) { step = 0; attempts = 0; }
      break;
    }
    case 2: sendATwithCheck("ATE0", "OK"); step = 3; break;
    case 3: sendATwithCheck("AT+CPIN?", "READY"); step = 4; break;
    case 4: clearBuffer(); sim.println("AT+CREG?"); step = 5; break;
    case 5: {
      String r = waitForResponse(1000);
      if (r.indexOf("+CREG: 0,1") >= 0 || r.indexOf("+CREG: 0,5") >= 0) {
        networkRegistered = true; Serial.println("Network registered");
      }
      step = 6;
      break;
    }
    case 6: configureSMSandCalls(); step = 7; break;
    case 7: checkSignalQuality(); step = 8; break;
    case 8:
      Serial.println("\nSIM INITIALIZATION COMPLETE");
      simInitialized = true;
      printConnectionStatus();
      break;
  }
}

void configureSMSandCalls() {
  if (!sendATwithCheck("AT+CMGF=1", "OK"))      { smsCallConfigOK = false; return; }
  if (!sendATwithCheck("AT+CNMI=2,2,0,0,0","OK")){ smsCallConfigOK = false; return; }
  if (!sendATwithCheck("AT+CLIP=1", "OK"))       { smsCallConfigOK = false; return; }
  sendAT("AT+CMGD=1,4");
  delay(1000);
  smsCallConfigOK = true;
  Serial.println("SMS/Call config OK");
}

bool sendATwithCheck(String command, String expectedResponse) {
  clearBuffer();
  sim.println(command);
  delay(AT_COMMAND_DELAY);
  String response = waitForResponse(2000);
  return (response.indexOf(expectedResponse) >= 0);
}

String waitForResponse(unsigned long timeout) {
  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (sim.available()) {
      response += (char)sim.read();
      if (response.length() > 1024) break;
    }
    if (response.indexOf("OK") != -1 || response.indexOf("ERROR") != -1) {
      delay(100);
      while (sim.available()) response += (char)sim.read();
      break;
    }
  }

  response.trim();
  return response;
}

void sendAT(String command) {
  sim.println(command);
  delay(AT_COMMAND_DELAY);
  clearBuffer();
  delay(200);
}

void clearBuffer() {
  while (sim.available()) sim.read();
}

void sendSMS(String number, String message) {
  if (!simReady) { Serial.println("Cannot send SMS - SIM not ready"); return; }

  Serial.println("\nSending SMS to: " + number);
  isSendingSMS = true;
  clearBuffer();

  sim.print("AT+CMGS=\""); sim.print(number); sim.println("\"");
  vTaskDelay(AT_COMMAND_DELAY / portTICK_PERIOD_MS);
  sim.print(message);
  vTaskDelay(100 / portTICK_PERIOD_MS);
  sim.write(26);
  vTaskDelay(SMS_SEND_DELAY / portTICK_PERIOD_MS);

  clearBuffer();
  isSendingSMS = false;
  Serial.println("SMS sent!");
  vTaskDelay(100 / portTICK_PERIOD_MS);
  updateStatusLEDs();
}

void hangUp() { sendAT("ATH"); }

// ============================================
// CONNECTION MONITORING
// ============================================
void checkSIMConnection() {
  if (isReconnecting || !simInitialized) return;
  if (millis() - lastSIMCheck < SIM_CHECK_INTERVAL) return;

  lastSIMCheck = millis();
  if (!pingSIM()) {
    Serial.println("!!! SIM CONNECTION LOST !!!");
    simReady = networkRegistered = smsCallConfigOK = false;
    hasSignal = false;
    updateStatusLEDs();
    attemptReconnect();
  }
}

bool pingSIM() {
  if (!simReady) return false;
  clearBuffer(); sim.println("AT");
  return (waitForResponse(1000).indexOf("OK") >= 0);
}

void attemptReconnect() {
  Serial.println("\n=== ATTEMPTING RECONNECTION ===");
  isReconnecting = true;
  blinkState = false;

  int attempts = 0;
  bool reconnected = false;

  while (attempts < MAX_RECONNECT_ATTEMPTS && !reconnected) {
    attempts++;
    Serial.print("\nAttempt "); Serial.print(attempts); Serial.print("/"); Serial.println(MAX_RECONNECT_ATTEMPTS);
    handleReconnectBlink();
    clearBuffer(); sim.println("AT"); delay(500);

    if (waitForResponse(1000).indexOf("OK") >= 0) {
      simReady = true;
      delay(1000);
      sendATwithCheck("ATE0", "OK");
      configureSMSandCalls();
      checkSignalQuality();
      reconnected = true;
    }

    for (int i = 0; i < 5; i++) { handleReconnectBlink(); delay(200); }
  }

  isReconnecting = false;
  digitalWrite(LED_YELLOW, LOW);

  if (!reconnected) {
    simReady = networkRegistered = smsCallConfigOK = false;
    hasSignal = false;
  }

  updateStatusLEDs();
}

void performHealthCheck() {
  if (millis() - lastHealthCheck < SIM_HEALTH_CHECK_INTERVAL) return;
  lastHealthCheck = millis();
  if (!simReady) return;

  Serial.println("\n=== HEALTH CHECK ===");
  if (!pingSIM()) { Serial.println("Ping failed"); return; }

  clearBuffer(); sim.println("AT+CREG?"); delay(500);
  String regResp = waitForResponse(2000);

  if (regResp.indexOf("+CREG: 0,1") >= 0 || regResp.indexOf("+CREG: 0,5") >= 0) {
    if (!networkRegistered) { networkRegistered = true; configureSMSandCalls(); }
    Serial.println("Network registered");
  } else {
    networkRegistered = false;
  }

  if (!smsCallConfigOK || !networkRegistered) configureSMSandCalls();

  checkSignalQuality();
  clearBuffer();
  Serial.println("=== HEALTH CHECK DONE ===\n");
}

void printConnectionStatus() {
  Serial.println("\n--- Connection Status ---");
  Serial.println("SIM Ready: "         + String(simReady ? "YES" : "NO"));
  Serial.println("Network Registered: "+ String(networkRegistered ? "YES" : "NO"));
  Serial.println("SMS/Call Config: "   + String(smsCallConfigOK ? "OK" : "FAIL"));
  Serial.println("Signal: "            + String(hasSignal ? "YES" : "NO"));
  if (hasSignal) Serial.println("RSSI: " + String(lastSignalQuality) + "/31");
  Serial.println("Balance Code: "      + (balanceCode != "" ? balanceCode : "Not set"));
  Serial.println("-------------------------\n");
}

String getHealthCheckReport() {
  String report = "=== HEALTH CHECK ===\n\n";
  report += "RELAY: "  + String(relayState ? "ON" : "OFF") + "\n";

  if (hasSignal) {
    int pct = map(lastSignalQuality, 0, 31, 0, 100);
    report += "SIGNAL: " + String(lastSignalQuality) + "/31 (" + String(pct) + "%)\n";
  } else {
    report += "SIGNAL: NO SIGNAL\n";
  }

  report += "SIM: " + String(simReady ? "OK" : "FAIL") + "\n";
  report += "SD: "  + String(sdReady ? "OK" : "FAIL")  + "\n";
  report += "USERS: "+ String(accessCount) + "/" + String(MAX_USERS) + "\n\n";
  report += getBalanceInfo();
  return report;
}

// ============================================
// SMS & CALL HANDLERS
// ============================================
void handleSMS(String data) {
  String sender = extractPhoneNumber(data);
  String text   = extractSMSText(data);

  Serial.println("\nSMS from: " + sender);
  Serial.println("Text: " + text);

  String role = checkAuthorization(sender);
  if (role == "") { Serial.println("UNAUTHORIZED"); return; }
  Serial.println("Authorized: " + role);

  if (text.indexOf("on") >= 0 && text.indexOf("off") < 0) {
    toggleRelay(true); blinkAllLEDsConfirmation(); return;
  }
  if (text.indexOf("off") >= 0) {
    toggleRelay(false); blinkAllLEDsConfirmation(); return;
  }

  if (role != "premium") {
    Serial.println("Premium command from Standard - denied");
    blinkAllLEDsConfirmation(); return;
  }

  if (text.indexOf("status") >= 0) {
    sendSMS(sender, "Relay: " + String(relayState ? "ON" : "OFF")); return;
  }

  if (text.indexOf("health") >= 0) {
    sendSMS(sender, getHealthCheckReport()); return;
  }

  if (text.indexOf("balance") >= 0) {
    int s = text.indexOf('*'); int h = text.indexOf('#');
    if (s >= 0 && h > s) saveBalanceCode(text.substring(s, h + 1));
    blinkAllLEDsConfirmation(); return;
  }

  if (text.indexOf("access") >= 0) {
    int p = text.indexOf('+');
    if (p >= 0) {
      String num = text.substring(p);
      int sp = num.indexOf(' '); if (sp > 0) num = num.substring(0, sp);
      addUserToList(num, "standard");
    }
    blinkAllLEDsConfirmation(); return;
  }

  if (text.indexOf("remove") >= 0) {
    int p = text.indexOf('+');
    if (p >= 0) {
      String num = text.substring(p);
      int sp = num.indexOf(' '); if (sp > 0) num = num.substring(0, sp);
      removeUserFromList(num);
    }
    blinkAllLEDsConfirmation(); return;
  }

  Serial.println("Unknown SMS command");
  blinkAllLEDsConfirmation();
}

void handleCall(String data) {
  String caller = extractPhoneNumber(data);
  Serial.println("\nCall from: " + caller);

  String role = checkAuthorization(caller);
  if (role == "") { Serial.println("UNAUTHORIZED"); hangUp(); return; }

  Serial.println("Authorized: " + role);
  toggleRelay(!relayState);
  hangUp();
}

String extractPhoneNumber(String data) {
  int start = data.indexOf("\"") + 1;
  int end   = data.indexOf("\"", start);
  return data.substring(start, end);
}

String extractSMSText(String data) {
  int textIndex = data.indexOf("\n");
  String text = data.substring(textIndex + 1);
  text.trim(); text.toLowerCase();
  return text;
}
