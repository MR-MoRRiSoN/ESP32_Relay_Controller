#pragma once

// ============================================
// HARDWARE PINS
// ============================================
#define SD_MISO     19
#define SD_MOSI     23
#define SD_SCK      18
#define SD_CS       5
#define RELAY_PIN   22
#define SIM_RX      4
#define SIM_TX      16

// LED Pins
#define LED_RED     33
#define LED_YELLOW  25
#define LED_GREEN   26

// Button Pin
#define BUTTON_PIN  32

// ============================================
// ACCESS CONTROL
// ============================================
#define MAX_USERS       50
#define SMS_MAX_LENGTH  150
#define MAX_SMS_PARTS   5

// ============================================
// SIM800L SETTINGS
// ============================================
#define SIM_BAUD_RATE         9600
#define SIM_INIT_TIMEOUT      60
#define SIM_INIT_RETRY_DELAY  2000
#define SIM_RESPONSE_TIMEOUT  2000
#define AT_COMMAND_DELAY      500
#define SMS_SEND_DELAY        2000
#define USSD_RESPONSE_TIMEOUT 15000

// ============================================
// BUTTON SETTINGS
// ============================================
#define BUTTON_DEBOUNCE_MS  50
#define BUTTON_LONG_PRESS_MS 3000

// ============================================
// CONNECTION MONITORING
// ============================================
#define SIM_CHECK_INTERVAL        15000
#define SIM_HEALTH_CHECK_INTERVAL 30000
#define RECONNECT_BLINK_INTERVAL  300
#define MAX_RECONNECT_ATTEMPTS    10
#define NO_SIGNAL_BLINK_INTERVAL  500
#define NETWORK_REG_TIMEOUT       60000

// ============================================
// SIGNAL QUALITY DISPLAY
// ============================================
#define SIGNAL_DISPLAY_TIME  3000
#define SIGNAL_BLINK_COUNT   3
#define SIGNAL_BLINK_SPEED   200

// ============================================
// FILE NAMES
// ============================================
#define RELAY_STATE_FILE   "/relay_state.txt"
#define ACCESS_LIST_FILE   "/access_list.txt"
#define ACCESS_LIST_TEMP   "/access_list_temp.txt"
#define BALANCE_CODE_FILE  "/balance_code.txt"
#define BALANCE_TEXT_FILE  "/balance_text.txt"

// ============================================
// ACCESS ENTRY STRUCT
// ============================================
struct AccessEntry {
  String number;
  String role;
};
