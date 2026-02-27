#pragma once
#include <Arduino.h>
#include "config.h"

void toggleRelay(bool state);
void saveRelayState();
void loadRelayState();
