#pragma once
#include <Arduino.h>
#include "config.h"

extern String balanceCode;
extern String lastBalanceText;
extern bool waitingForUSSD;
extern unsigned long ussdRequestTime;

void loadBalanceCode();
void saveBalanceCode(String code);
void saveBalanceText(String text);
String checkBalance();
void handleUSSDResponse(String data);
String getBalanceInfo();
