#pragma once
#include <Arduino.h>
#include "config.h"

void updateStatusLEDs();
void testAllLEDs();
void blinkAllLEDsConfirmation();
void showSignalQualityAnimated();
void handleReconnectBlink();
void handleNoSignalBlink();
