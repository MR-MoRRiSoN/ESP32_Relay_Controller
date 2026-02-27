#include "SerialCommands.h"
#include "RelayManager.h"
#include "AccessControl.h"
#include "BalanceChecker.h"
#include "SignalManager.h"
#include "SimManager.h"
#include "LedManager.h"

extern bool relayState;
extern bool sdReady;
extern bool simReady;
extern bool simInitialized;
extern bool networkRegistered;

void processSerialCommand(String cmd) {
  cmd.trim();
  Serial.println("\nCommand: " + cmd);

  int spaceIndex = cmd.indexOf(' ');
  String mainCmd = (spaceIndex > 0) ? cmd.substring(0, spaceIndex) : cmd;
  String params  = (spaceIndex > 0) ? cmd.substring(spaceIndex + 1) : "";
  mainCmd.toLowerCase();

  if      (mainCmd == "on")       toggleRelay(true);
  else if (mainCmd == "off")      toggleRelay(false);
  else if (mainCmd == "toggle")   toggleRelay(!relayState);
  else if (mainCmd == "status")   printStatus();
  else if (mainCmd == "health")   Serial.println(getHealthCheckReport());
  else if (mainCmd == "testleds") testAllLEDs();
  else if (mainCmd == "signal")   showSignalQualityAnimated();
  else if (mainCmd == "reconnect") attemptReconnect();
  else if (mainCmd == "setbalance") {
    if (params.length() == 0) { Serial.println("Usage: setbalance *111*1#"); return; }
    saveBalanceCode(params);
  }
  else if (mainCmd == "checkbalance") {
    Serial.println("Checking balance...");
    Serial.println("Result: " + checkBalance());
  }
  else if (mainCmd == "balanceinfo") Serial.println("\n" + getBalanceInfo());
  else if (mainCmd == "adduser") {
    if (params.length() == 0) { Serial.println("Usage: adduser +995XXX standard/premium"); return; }
    int roleIndex = params.indexOf(' ');
    if (roleIndex < 0) { Serial.println("Missing role!"); return; }
    addUserToList(params.substring(0, roleIndex), params.substring(roleIndex + 1));
  }
  else if (mainCmd == "removeuser") {
    if (params.length() == 0) { Serial.println("Usage: removeuser +995XXX"); return; }
    removeUserFromList(params);
  }
  else if (mainCmd == "listusers") listUsers();
  else if (mainCmd == "help")      printHelp();
  else Serial.println("Unknown command. Type 'help'");
}

void printHelp() {
  Serial.println("\n========================================");
  Serial.println("          AVAILABLE COMMANDS");
  Serial.println("========================================");
  Serial.println("\nRELAY:   on | off | toggle");
  Serial.println("STATUS:  status | health | signal");
  Serial.println("BALANCE: setbalance *111# | checkbalance | balanceinfo");
  Serial.println("SIM:     reconnect | testleds");
  Serial.println("USERS:   adduser +995XXX standard/premium");
  Serial.println("         removeuser +995XXX | listusers");
  Serial.println("\nSMS (standard): on | off");
  Serial.println("SMS (premium):  on | off | status | health | balance | access | remove");
  Serial.println("\nBUTTON: short=toggle relay | long=signal");
  Serial.println("LEDs:   red=SD error | yellow=reconnecting | green=relay ON");
  Serial.println("========================================\n");
}

void printStatus() {
  Serial.println("\n========================================");
  Serial.println("          SYSTEM STATUS");
  Serial.println("========================================");
  Serial.println("Relay:   " + String(relayState ? "ON" : "OFF"));
  Serial.println("SIM:     " + String(!simInitialized ? "INITIALIZING" : simReady ? "READY" : "NOT READY"));
  Serial.println("Network: " + String(networkRegistered ? "REGISTERED" : "NOT REGISTERED"));

  if (hasSignal) {
    Serial.println("Signal:  " + String(lastSignalQuality) + "/31 (" +
                   String(map(lastSignalQuality, 0, 31, 0, 100)) + "%) [" +
                   String(getSignalBars()) + "/3 bars]");
  } else {
    Serial.println("Signal:  NO SIGNAL");
  }

  Serial.println("SD:      " + String(sdReady ? "OK" : "FAILED"));
  Serial.println("Users:   " + String(accessCount) + "/" + String(MAX_USERS));
  Serial.println("Uptime:  " + String(millis() / 1000) + "s");
  Serial.println("Heap:    " + String(ESP.getFreeHeap()) + " bytes");
  Serial.println("\nBalance:\n" + getBalanceInfo());
  Serial.println("========================================\n");
}
