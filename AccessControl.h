#pragma once
#include <Arduino.h>
#include "config.h"

extern AccessEntry accessList[MAX_USERS];
extern int accessCount;

void loadAccessList();
void saveAccessList();
String checkAuthorization(String number);
bool addUserToList(String number, String role);
bool removeUserFromList(String number);
void listUsers();
