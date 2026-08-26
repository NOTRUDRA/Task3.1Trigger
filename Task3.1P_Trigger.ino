#include <WiFiNINA.h>
#include <PubSubClient.h>
#include <BH1750.h>
#include <Wire.h>

// Wi-Fi credentials
#define WIFI_SSID "Airtel_Only Work"
#define WIFI_PASSWORD "Revenge#2231"

// HiveMQ Cloud
#define MQTT_SERVER "75f62555733447c7af02ad3978822819.s1.eu.hivemq.cloud"
#define MQTT_PORT 8883
#define MQTT_TOPIC "sensor/light"

#define MQTT_USER "Rudra"
#define MQTT_PASSWORD "rudra@ff"

// light threshold
const float lightThreshold = 50.0;

BH1750 lightSensor;
WiFiSSLClient wifiClient;
PubSubClient mqttClient(wifiClient);

bool sunlightOn = false;   //sunlight state

void connectWiFi()   // Connect to wifi
{

  Serial.print("Connecting to WiFi");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}


void connectMQTT()   //connect to HiveMQ
{

  while (!mqttClient.connected()) {

    Serial.print("Connecting to HiveMQ...");

    if (mqttClient.connect("ArduinoNano33IoT", MQTT_USER, MQTT_PASSWORD)) {

      Serial.println(" connected!");

    } else {

      Serial.print(" failed, state: ");
      Serial.println(mqttClient.state());

      delay(5000);
    }
  }
}


void setup() {

  Serial.begin(9600);

  Wire.begin();  

  
  if (lightSensor.begin())   //sensor start
  {

    Serial.println("BH1750 initialized successfully!");

  } else {

    Serial.println("BH1750 initialization failed!");

    while (1);
  }

  connectWiFi();  //connect to wifi

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);  //setup server

  connectMQTT();  //connect to HiveMQ

  Serial.println("System ready!");
}


void loop()
{
  
  if (WiFi.status() != WL_CONNECTED) connectWiFi();   //wifi connection check
  
  if (!mqttClient.connected()) connectMQTT();   //checks for MQTT connection

  mqttClient.loop();

  float light = lightSensor.readLightLevel();  //to read light level

  Serial.print("Light level: ");
  Serial.print(light);
  Serial.println(" lux");


  
  if (light > lightThreshold && !sunlightOn)   // sunlight has started
  {

    mqttClient.publish(MQTT_TOPIC, "SUNLIGHT_START");
    Serial.println("SUNLIGHT_START sent");
    sunlightOn = true;
  }

 
  else if (light <= lightThreshold && sunlightOn)     // sunlight has stopped
  {

    mqttClient.publish(MQTT_TOPIC, "SUNLIGHT_STOP");
    Serial.println("SUNLIGHT_STOP sent");
    sunlightOn = false;
  }


  delay(1000);
}