#ifndef CONFIG_H
#define CONFIG_H

const char* const AP_SSID = "ESP32 Door Control Webserver";
const char* const AP_PASSWORD = "12345678";
const uint8_t AP_CHANNEL = 1;
const bool AP_HIDDEN = false;
const uint8_t AP_MAX_CONNECTIONS = 6;

const uint8_t WEB_SERVER_PORT = 80;

// Chọn 1 relay có sẵn dựa trên dataset của board ESP32-S3 6CH Relay, có thể thay đổi tùy theo nhu cầu
const uint8_t RELAY_PIN = 1;
// const uint8_t RELAY_PIN = 2;
// const uint8_t RELAY_PIN = 41;
// const uint8_t RELAY_PIN = 42;
// const uint8_t RELAY_PIN = 45;
// const uint8_t RELAY_PIN = 46;

const uint8_t RELAY_ON = HIGH;
const uint8_t RELAY_OFF = LOW;

const uint16_t DOOR_OPEN_TIME = 5*60*1000;

const char* const USERS_FILE = "/users.json";
const uint8_t MAX_USERS = 100;

#endif // CONFIG_H