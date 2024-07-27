// Blynk Configs
#define BLYNK_TEMPLATE_ID "Blynk Template ID"
#define BLYNK_TEMPLATE_NAME "Blynk Template Name"
#define BLYNK_AUTH_TOKEN "Blynk Auth Token"
#include <BlynkSimpleEsp8266.h>
#include <Servo.h>
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <cstring>


// IR Config
int hasObstacle = HIGH;
bool isProcessing = false;
bool response_received = false;

// Server/WiFi Credentials
const char* ssid = "SSID";
const char* password = "Password";

// ESP-NOW Configs
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct response_payload {
    char code[4];
    bool success;
    char message[100];
} response_payload;

response_payload receivedResponse;
response_payload sendResponse;

void sentCallback(uint8_t *macAddr, uint8_t status) {
  Serial.print("Last Packet Send Status: ");
  if (status == 0){
    Serial.println("Delivery success");
  }
  else{
    Serial.println("Delivery fail");
  }
  ESP.deepSleep(0.16 * 60 * 1.0e6, WAKE_RF_DEFAULT);
}

void receiveCallback(uint8_t * macAddr, uint8_t *incomingData, uint8_t dataLen) {
  memcpy(&receivedResponse, incomingData, sizeof(receivedResponse));
  Serial.print("Classification: ");
  Serial.println(receivedResponse.message);

  char classification[100];
  strcpy(classification, receivedResponse.message);

  if (isProcessing == true) {
    isProcessing = false;

    if (strcmp(classification, "plastic") == 0) {
      response_received = true;
      Blynk.syncVirtual(V22);
      toggleActuator(180);
    }
    else if (strcmp(classification, "paper") == 0) {
      response_received = true;
      Blynk.syncVirtual(V21);
      toggleActuator(0);
    }
    else if (strcmp(classification, "other") == 0) {
      response_received = true;
      Blynk.syncVirtual(V23);
      toggleActuator(90);
    }
    else {
      Serial.println("Something went wrong.");
    }
  } else {
    isProcessing = false;
  }
}

// Ultrasonic Configs
#define SOUND_VELOCITY 0.034
#define CM_TO_INCH 0.393701

const int ir_pin            = 16;
const int paper_trigpin     = 13;
const int paper_echopin     = 15;
const int plastic_trigpin   = 14;
const int plastic_echopin   = 12;
const int foreign_trigpin   = 0;
const int foreign_echopin   = 2;

long duration, distanceInch;
long plastic_distance, paper_distance, foreign_distance;
float plastic_capacity, paper_capacity, foreign_capacity;

// Servo Configs
Servo rotating_servo;
Servo door_servo;

// Blynk Config
BlynkTimer timer;

BLYNK_CONNECTED() {
  Serial.println("Blynk: Connection Established");
  delay(3000);
}

BLYNK_WRITE(V21)
{   
  int value = param.asInt();
  value += 1;

  if(response_received == true){
    if(!value) {
      response_received = false;
      Blynk.virtualWrite(V21, 1);
    } else {
      response_received = false;
      Blynk.virtualWrite(V21, value);
    }
  }
}

BLYNK_WRITE(V22)
{   
  int value = param.asInt();
  value += 1; 

  if(response_received == true){
    if(!value) {
      response_received = false;
      Blynk.virtualWrite(V22, 1);
    } else {
      response_received = false;
      Blynk.virtualWrite(V22, value);
    }
  }
}

BLYNK_WRITE(V23)
{   
  int value = param.asInt();
  value += 1;

  if(response_received == true){
    if(!value) {
      response_received = false;
      Blynk.virtualWrite(V23, 1);
    } else {
      response_received = false;
      Blynk.virtualWrite(V23, value);
    }
  }
}





// System Init
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(ir_pin, INPUT);

  rotating_servo.attach(5, 544, 2400);
  door_servo.attach(4, 544, 2400);
  
  rotating_servo.write(90);
  door_servo.write(0);

  InitializeESPNOW();
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);
  timer.setInterval(1000L, updateStorageCapacity);
}

void loop() {
  Blynk.run();
  timer.run();

  hasObstacle = digitalRead(ir_pin);

  if(hasObstacle == HIGH && isProcessing == false) {
    isProcessing = true;

    sendResponse.success = true;
    strcpy(sendResponse.code, "200");
    strcpy(sendResponse.message, "Object Detected");

    esp_now_send(broadcastAddress, (uint8_t *) &sendResponse, sizeof(sendResponse));

    delay(10000);
  }
}

void InitializeESPNOW() {
  WiFi.mode(WIFI_STA);

   if (esp_now_init() != 0) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_COMBO, 1, NULL, 0);
  
  esp_now_register_recv_cb(receiveCallback);
  esp_now_register_send_cb(sentCallback);

  Serial.println("ESP-NOW: Connection Established");
}

long readTime(int trigPin, int echoPin)
{
  pinMode(trigPin, OUTPUT);
  digitalWrite(echoPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  pinMode(echoPin, INPUT);
  
  return pulseIn(echoPin, HIGH);
}

void updateStorageCapacity(){
  paper_distance = readTime(paper_trigpin, paper_echopin) * SOUND_VELOCITY / 1 * CM_TO_INCH;
  plastic_distance = readTime(plastic_trigpin, plastic_echopin) * SOUND_VELOCITY / 1 * CM_TO_INCH;
  foreign_distance = readTime(foreign_trigpin, foreign_echopin) * SOUND_VELOCITY / 1 * CM_TO_INCH;
  
  paper_capacity = floatMap(paper_distance, 1, 8, 100.0, 0.0);
  plastic_capacity = floatMap(plastic_distance, 1, 8, 100.0, 0.0);
  foreign_capacity = floatMap(foreign_distance, 1, 8, 100.0, 0.0);
  
  Blynk.virtualWrite(V3, plastic_capacity);
  Blynk.virtualWrite(V4, paper_capacity);
  Blynk.virtualWrite(V5, foreign_capacity);

  delay(1000);
}

void toggleActuator(int angle){
  rotating_servo.write(angle);
  delay(2000);
  door_servo.write(90);
  delay(2000);
  door_servo.write(0);
  delay(2000);
  rotating_servo.write(90);
  delay(2000);
}

float floatMap(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
