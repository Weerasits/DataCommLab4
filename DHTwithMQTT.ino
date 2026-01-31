#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <SimpleDHT.h>

// --- ตั้งค่า WiFi และ MQTT ---
const char* ssid = "PONG";
const char* password = "abc123456";
const char* mqtt_server = "test.mosquitto.org";

// --- ตั้งค่า DHT และ LED ---
int pinDHT11 = D4;
SimpleDHT11 dht11(pinDHT11);
int ledPin = D1; // ใช้ D1 เป็นตัวแทน LED หลัก

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastDHTRead = 0;
const long interval = 2000; // อ่านค่าทุก 2 วินาที

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected. IP address: ");
  Serial.println(WiFi.localIP());
}

// ฟังก์ชันรับคำสั่งจาก MQTT (Callback)
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  // ควบคุม LED ผ่าน MQTT
  if (String(topic) == "Yedyub") {
    if (message == "1") {
      digitalWrite(ledPin, LOW); // เปิดไฟ (สำหรับบอร์ดที่ Active Low)
    } else if (message == "0") {
      digitalWrite(ledPin, HIGH); // ปิดไฟ
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe("Yedyub"); // Subscribe รอรับคำสั่ง
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH); // เริ่มต้นปิดไฟไว้ก่อน
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // อ่านค่า DHT ทุกๆ 2 วินาที (ไม่ใช้ delay)
  unsigned long currentMillis = millis();
  if (currentMillis - lastDHTRead >= interval) {
    lastDHTRead = currentMillis;

    byte temperature = 0;
    byte humidity = 0;
    int err = SimpleDHTErrSuccess;
    
    if ((err = dht11.read(&temperature, &humidity, NULL)) == SimpleDHTErrSuccess) {
      Serial.print("Temp: "); Serial.print((int)temperature); Serial.println(" *C");
      
      // เงื่อนไขส่งค่า MQTT ตามที่คุณต้องการ
      if (temperature > 30) {
        client.publish("Yedyub", "1");
        Serial.println("Action: Publish 1 (Temp > 25)");
      } else {
        client.publish("Yedyub", "0");
        Serial.println("Action: Publish 0 (Temp <= 25)");
      }
    } else {
      Serial.print("Read DHT11 failed, err=");
      Serial.println(err);
    }
  }
}