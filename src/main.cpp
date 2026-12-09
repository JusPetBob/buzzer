#include <Arduino.h>
#include <WiFi.h>

#include "config.h"

volatile bool buzzer_pressed = false;
ulong buzzer_time = 0;

float f_brightness = L_BRIGTHNES / 100.0f;

bool host = false;

struct {
  bool active;
  u32_t duration;
  ulong curr_time;
  rgb return_color;
} _flash_light;

void set_color(const rgb& color) {
  analogWrite(LED_R_PIN, uint8_t(255 - color.r * f_brightness));
  analogWrite(LED_G_PIN, uint8_t(255 - color.g * f_brightness));
  analogWrite(LED_B_PIN, uint8_t(255 - color.b * f_brightness));
}

void flash_light(const u32_t duration,const rgb& flash_color,const rgb& return_color) {
  _flash_light.active=true;
  _flash_light.curr_time=millis();
  _flash_light.duration=duration;
  set_color(flash_color);
  _flash_light.return_color=return_color;
}


WiFiServer server(SERVER_PORT);
WiFiClient clients[MAX_BUZZERS];
String buffers[MAX_BUZZERS];

ulong lastSeen[MAX_BUZZERS] = {0};

int _button = -1;
bool _button_pressed = false;
bool _button_blocked = false;



void handle_host(){
  WiFiClient newClient = server.accept();

  if (newClient) {
    bool assigned = false;
    
      for (int i = 0; i < MAX_BUZZERS; i++) {
      if (!clients[i] || !clients[i].connected()) {
        clients[i] = newClient;
        buffers[i] = "";
        lastSeen[i] = millis();

        DEBUG_PRINT("Client connected at index %d\n", i);
        assigned = true;

        flash_light(FLASH_DURATION_ON_CONNECT,{40,40,40},BUZZER_HOST_COLOR);
        break;
      }
      }

      if (!assigned) {
      newClient.stop();
      }
  }

  for (int i = 0; i < MAX_BUZZERS; i++) {

    if (!clients[i]) continue;

    while (clients[i].available()) {
      char c = clients[i].read();

      if (c == '\n') {
        lastSeen[i] = millis();

        if (buffers[i] != "PING") {
          DEBUG_PRINT("Client %d: %s\n",
              i,
              buffers[i].c_str()
          );

          // manage recive

          String route = "GET /" + String(com_get.i);
          if (buffers[i].startsWith(route)){
            DEBUG_PRINTLN("sending index");

            clients[i].print("SET /");
            clients[i].print(com_get.i);
            clients[i].print(" ");
            clients[i].write(uint8_t(i));
            clients[i].println();
          }
          route = "SET /" + String(com_get.p);
          if (buffers[i].startsWith(route) && !_button_blocked){
              _button_blocked = true;
              _button_pressed = true;
              _button = i;
          }

        }

        buffers[i] = "";
      } else if (c != '\r') {
        buffers[i] += c;
      }
    }

    if (clients[i] && millis() - lastSeen[i] > CLIENT_TIMEOUT) {
        DEBUG_PRINT("Client %d disconnected (timeout)\n", i);

        clients[i].stop();
        buffers[i] = "";
        lastSeen[i] = 0;
    }

  }

  if (_button_pressed) {
    set_color(BUZZER_COLORS[_button]);

    for (int i = 0; i < MAX_BUZZERS; i++) {
        if (!clients[i]) continue;

        if (i != _button) {
            clients[i].print("SET /");
            clients[i].print(com_get.p);
            clients[i].print(" ");
            clients[i].write(uint8_t(_button));
            clients[i].println();
        }
    }

    _button_pressed = false;
  }

  if (_button_blocked && buzzer_pressed) {
    set_color(BUZZER_HOST_COLOR);
    _button_blocked = false;
  }
}

WiFiClient client;
int client_id = -1;

ulong client_time = 0;
bool blink = false;
String buffer;

ulong heartbeat_time = 0;

void handle_client() {
  if (millis()>client_time+1000){
    //DEBUG_.println(WiFi.status());

    if (WiFi.status() != WL_CONNECTED) {
      //DEBUG_.println("WiFi disconnected");
      blink = !blink;
      set_color(blink ? rgb{100, 100, 100} : rgb{0, 0, 0});
    } 

    if (!client.connected()) {
      if (client.connect(IP, SERVER_PORT)) {
        DEBUG_PRINTLN("client reconnected");

        client_id = -1;
      }
    } else if (client_id == -1) {
      DEBUG_PRINTLN("client requesting index");

      client.print("GET /");
      client.println(com_get.i);
    }

    client_time = millis();
  }

  if (client.connected()) {
    if (client.available()) {
      while (client.available()) {
          char c = client.read();

          if (c == '\n') {
              DEBUG_PRINT("Client %d: %s\n",
                  client_id,
                  buffer.c_str()
              );

              // manage recive
              String route = "SET /" + String(com_get.i);
              if (buffer.startsWith(route)){
                  client_id = uint8_t(buffer[7]);
                  set_color(BUZZER_COLORS[client_id]);
              }
              route = "SET /" + String(com_get.p);
              if (buffer.startsWith(route)){
                  flash_light(FLASH_DURATION_ON_PRESS, BUZZER_COLORS[uint8_t(buffer[7])], BUZZER_COLORS[client_id]);
              }

              buffer = "";
          } else if (c != '\r') {
              buffer += c;
          }
      }
    }

    if (millis() - heartbeat_time >= 1000) {
        client.println("PING");
        heartbeat_time = millis();
    }

    if (buzzer_pressed) {
        client.print("SET /");
        client.println(com_get.p);
        noInterrupts();
        buzzer_pressed = false;
        interrupts();
    }

  }
}

void setup_wifi(bool _host) {
  if (_host) {
    WiFi.mode(WIFI_AP);

    WiFi.softAPConfig(
        IP,
        IP,
        IPAddress(255, 255, 255, 0)
    );
    WiFi.softAP(ssid, pass, 1, HIDE_SSID, MAX_BUZZERS);

    server.begin();
  } else {
    WiFi.begin(ssid, pass);
    client.connect(IP,SERVER_PORT);
  }
}

void buzzer_change() {
  bool state = !digitalRead(BUZZER_PIN);

  if (millis()>buzzer_time+100 && state && !buzzer_pressed) {
    buzzer_pressed = true;
  } else if (!state && buzzer_pressed) {
    buzzer_pressed = false;
  }

}

void init_hardware() {
  // led
  pinMode(LED_R_PIN, OUTPUT);
  analogWrite(LED_R_PIN, 255);

  pinMode(LED_G_PIN, OUTPUT);
  analogWrite(LED_G_PIN, 255);

  pinMode(LED_B_PIN, OUTPUT);
  analogWrite(LED_B_PIN, 255);
 
  attachInterrupt(digitalPinToInterrupt(BUZZER_PIN), buzzer_change, CHANGE);
}

void setup() {
  init_hardware();

  Serial.begin(BAUD_RATE);
  //delay(2000);

  set_color({50,50,50});

  ulong l = millis()+2000; // 2 seconds 
  noInterrupts();
  buzzer_pressed = false;
  interrupts();

  while (millis()<l) {
    if (buzzer_pressed) {
      host = true;
      break;
    }
  }
  //host = true; // only for set host 
  
  noInterrupts();
  buzzer_pressed = false;
  interrupts();

  setup_wifi(host);

  if (host) {
    set_color(BUZZER_HOST_COLOR);
  }

  DEBUG_PRINTLN("init done");
}

void loop() {
  //DEBUG_.println(buzzer_last);
  // put your main code here, to run repeatedly:
  /*
  if (buzzer_pressed) {
    DEBUG_.println("pressed");

    noInterrupts();
    buzzer_pressed = false;
    interrupts();
  }
  */

  if (_flash_light.active){
    if (_flash_light.curr_time+_flash_light.duration <= millis()){
      set_color(_flash_light.return_color);
      _flash_light.active=false;
    }
  }

  if (host){
    handle_host();
  } else {
    handle_client();
  }
}
