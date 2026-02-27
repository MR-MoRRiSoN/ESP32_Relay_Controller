#pragma once
#include <Arduino.h>
#include <HardwareSerial.h>
#include "config.h"

extern HardwareSerial sim;
extern bool simReady;
extern bool simInitialized;
extern bool networkRegistered;
extern bool smsCallConfigOK;

void initializeSIMBackground();
void configureSMSandCalls();
bool sendATwithCheck(String command, String expectedResponse);
String waitForResponse(unsigned long timeout);
void sendAT(String command);
void clearBuffer();
void sendSMS(String number, String message);
void hangUp();
void checkSIMConnection();
bool pingSIM();
void attemptReconnect();
void performHealthCheck();
void printConnectionStatus();
String getHealthCheckReport();
void handleSMS(String data);
void handleCall(String data);
String extractPhoneNumber(String data);
String extractSMSText(String data);
