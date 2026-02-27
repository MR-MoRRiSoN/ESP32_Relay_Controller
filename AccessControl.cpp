#include "AccessControl.h"
#include <SD.h>

extern bool sdReady;
extern SemaphoreHandle_t sdMutex;

AccessEntry accessList[MAX_USERS];
int accessCount = 0;

void loadAccessList() {
  Serial.println("\nLoading access list...");
  accessCount = 0;

  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    if (!SD.exists(ACCESS_LIST_FILE)) {
      Serial.println("No access list found - creating empty file");
      File file = SD.open(ACCESS_LIST_FILE, FILE_WRITE);
      if (file) file.close();
      xSemaphoreGive(sdMutex);
      return;
    }

    File file = SD.open(ACCESS_LIST_FILE, FILE_READ);
    if (!file) {
      xSemaphoreGive(sdMutex);
      return;
    }

    while (file.available() && accessCount < MAX_USERS) {
      String line = file.readStringUntil('\n');
      line.trim();

      if (line.length() > 0) {
        int commaIndex = line.indexOf(',');
        if (commaIndex > 0) {
          accessList[accessCount].number = line.substring(0, commaIndex);
          accessList[accessCount].role   = line.substring(commaIndex + 1);
          accessList[accessCount].role.trim();
          accessList[accessCount].role.toLowerCase();

          Serial.print("  "); Serial.print(accessList[accessCount].number);
          Serial.print(" - "); Serial.println(accessList[accessCount].role);
          accessCount++;
        }
      }
    }

    file.close();
    Serial.print("Loaded "); Serial.print(accessCount);
    Serial.print("/"); Serial.print(MAX_USERS); Serial.println(" users");

    xSemaphoreGive(sdMutex);
  }
}

void saveAccessList() {
  if (!sdReady) return;

  if (xSemaphoreTake(sdMutex, portMAX_DELAY) == pdTRUE) {
    SD.remove(ACCESS_LIST_TEMP);
    File tempFile = SD.open(ACCESS_LIST_TEMP, FILE_WRITE);

    if (!tempFile) {
      Serial.println("Failed to save access list");
      xSemaphoreGive(sdMutex);
      return;
    }

    for (int i = 0; i < accessCount; i++) {
      tempFile.print(accessList[i].number);
      tempFile.print(",");
      tempFile.println(accessList[i].role);
    }
    tempFile.flush();
    tempFile.close();

    SD.remove(ACCESS_LIST_FILE);
    SD.rename(ACCESS_LIST_TEMP, ACCESS_LIST_FILE);

    Serial.println("Access list saved");
    xSemaphoreGive(sdMutex);
  }
}

String checkAuthorization(String number) {
  number.trim();
  for (int i = 0; i < accessCount; i++) {
    if (accessList[i].number == number) return accessList[i].role;
  }
  return "";
}

bool addUserToList(String number, String role) {
  if (accessCount >= MAX_USERS) { Serial.println("Access list full!"); return false; }

  for (int i = 0; i < accessCount; i++) {
    if (accessList[i].number == number) { Serial.println("User already exists!"); return false; }
  }

  role.trim(); role.toLowerCase();
  if (role != "standard" && role != "premium") { Serial.println("Invalid role!"); return false; }

  accessList[accessCount].number = number;
  accessList[accessCount].role   = role;
  accessCount++;
  saveAccessList();

  Serial.println("User added: " + number + " (" + role + ")");
  return true;
}

bool removeUserFromList(String number) {
  number.trim();

  for (int i = 0; i < accessCount; i++) {
    if (accessList[i].number == number) {
      for (int j = i; j < accessCount - 1; j++) accessList[j] = accessList[j + 1];
      accessCount--;
      saveAccessList();
      Serial.println("User removed: " + number);
      return true;
    }
  }

  Serial.println("User not found!");
  return false;
}

void listUsers() {
  Serial.println("\nAuthorized numbers:");
  if (accessCount == 0) { Serial.println("  (empty)"); return; }

  for (int i = 0; i < accessCount; i++) {
    Serial.print("  "); Serial.print(i + 1); Serial.print(". ");
    Serial.print(accessList[i].number); Serial.print(" - ");
    Serial.println(accessList[i].role);
  }
  Serial.print("\nTotal: "); Serial.print(accessCount);
  Serial.print("/"); Serial.println(MAX_USERS);
}
