#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>

#define LED_RED 25
#define LED_GREEN 26
#define LED_BLUE 27
#define SERVO_PIN 13

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqttServer = "broker.hivemq.com";
const char* cmdTopic = "intech/lesson8/step-baku/cmd";
const char* statusTopic = "intech/lesson8/step-baku/status";

WiFiClient espClient;
PubSubClient mqtt(espClient);
Servo servo1;
String serialLine;

void setLeds(int r, int g, int b) {
  digitalWrite(LED_RED, r);
  digitalWrite(LED_GREEN, g);
  digitalWrite(LED_BLUE, b);
}

String runCommand(String cmd) {
  if (cmd == "on" || cmd == "all") setLeds(HIGH, HIGH, HIGH);
  else if (cmd == "off" || cmd == "all off") setLeds(LOW, LOW, LOW);
  else if (cmd == "red" || cmd == "red on") digitalWrite(LED_RED, HIGH);
  else if (cmd == "green" || cmd == "green on") digitalWrite(LED_GREEN, HIGH);
  else if (cmd == "blue" || cmd == "blue on") digitalWrite(LED_BLUE, HIGH);
  else if (cmd == "red off") digitalWrite(LED_RED, LOW);
  else if (cmd == "green off") digitalWrite(LED_GREEN, LOW);
  else if (cmd == "blue off") digitalWrite(LED_BLUE, LOW);
  else if (cmd == "servo left" || cmd == "left") servo1.write(180);
  else if (cmd == "servo right" || cmd == "right") servo1.write(0);
  else if (cmd == "servo center" || cmd == "center") servo1.write(90);
  else return "Unknown command: " + cmd;
  return "OK: " + cmd;
}

void handleCommand(String voice) {
  voice.trim();
  voice.toLowerCase();
  if (voice.length() == 0) return;
  Serial.println("Command: " + voice);
  String result = runCommand(voice);
  Serial.println(result);
  if (mqtt.connected()) mqtt.publish(statusTopic, result.c_str());
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String voice;
  for (unsigned int i = 0; i < length; i++) voice += (char)payload[i];
  handleCommand(voice);
}

void connectMqtt() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT... ");
    String clientId = "esp32-lesson8-" + String(random(0xffff), HEX);
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("connected");
      mqtt.subscribe(cmdTopic);
      mqtt.publish(statusTopic, "ESP32 online");
    } else {
      Serial.println("failed, retry in 2 s");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  servo1.attach(SERVO_PIN);
  servo1.write(90);

  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println(" connected");

  mqtt.setServer(mqttServer, 1883);
  mqtt.setCallback(onMessage);
  connectMqtt();
  Serial.println("Ready. Say: red, green, blue, on, off, servo left, servo right, servo center");
}

void loop() {
  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == '#') {
      handleCommand(serialLine);
      serialLine = "";
    } else {
      serialLine += c;
    }
  }
}
