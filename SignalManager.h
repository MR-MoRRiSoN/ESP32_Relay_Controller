#pragma once
#include <Arduino.h>
#include "config.h"

extern int lastSignalQuality;
extern bool hasSignal;

void checkSignalQuality();
int getSignalBars();
