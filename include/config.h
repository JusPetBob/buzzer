#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <WiFi.h>

struct rgb {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct ComCommands {
    int i = 1;
    int p = 2;
};


// Pin definitions
#define LED_R_PIN     4
#define LED_G_PIN     3
#define LED_B_PIN     2
#define BUZZER_PIN    1

// Config
//#define DEBUG 1 //debug mode (set as build flag)

#define FLASH_DURATION_ON_PRESS 2000 // time to flash the pressed buzzer-color in ms

#define FLASH_DURATION_ON_CONNECT 500 // time to flash the host buzzer on a connect of a client in ms

#define L_BRIGTHNES   100 // in percent

#define MAX_BUZZERS   10


const rgb BUZZER_HOST_COLOR = {220, 220, 220};
const rgb BUZZER_COLORS[MAX_BUZZERS] = {
    {0, 255, 0},
    {255, 0, 0},
    {0, 0, 255},
    {252, 255, 0},
    {0, 255, 255},
    {255, 0, 255},
    {255, 153, 0},
    {153, 0, 255},
    {0, 255, 153},
    {255, 50, 153}
}; // as many colors as in MAX_BUZZERS defined

// Other configuration
#define BAUD_RATE     115200

// Network

#define CLIENT_TIMEOUT 5000

#define SERVER_PORT   80

const char* ssid = "esp-buzzer-net";
const char* pass = "sHu§&/()<dfg*zUeK§$rt4234?$2";

#define HIDE_SSID 1

const IPAddress IP(192, 168, 4, 1);


// Definitions
const ComCommands com_get;


#ifdef DEBUG
  #define DEBUG_PRINT(...)   Serial.printf(__VA_ARGS__)
  #define DEBUG_PRINTLN(...) Serial.printf(__VA_ARGS__); Serial.println()
#else
  #define DEBUG_PRINT(...)
  #define DEBUG_PRINTLN(...)
#endif

#endif