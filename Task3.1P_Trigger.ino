#include <WiFiNINA.h>
#include <PubSubClient.h>
#include <BH1750.h>
#include <Wire.h>

// Wi-Fi credentials
#define WIFI_SSID "Airtel_Only Work"
#define WIFI_PASSWORD "Revenge#2231"

// HiveMQ Cloud connection details
#define MQTT_SERVER "75f62555733447c7af02ad3978822819.s1.eu.hivemq.cloud"
#define MQTT_PORT 8883
#define MQTT_TOPIC "sensor/light"

#define MQTT_USER "Rudra"
#define MQTT_PASSWORD "rudra@ff"

// Light level above this value is treated as sunlight
const float lightThreshold = 50.0;

BH1750 lightSensor;
WiFiSSLClient wifiClient;
PubSubClient mqttClient(wifiClient);

// Stores the current sunlight state
bool sunlightOn = false;

// Connect the Arduino to the Wi-Fi network
void connectWiFi()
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

// Connect the Arduino to the HiveMQ MQTT broker
void connectMQTT()
{
  while (!mqttClient.connected()) {

    Serial.print("Connecting to HiveMQ...");

    if (mqttClient.connect("ArduinoNano33IoT", MQTT_USER, MQTT_PASSWORD)) {

      Serial.println(" connected!");

    } else {

      Serial.print(" failed, state: ");
      Serial.println(mqttClient.state());

      // Wait before trying to connect again
      delay(5000);
    }
  }
}

void setup()
{
  Serial.begin(9600);

  Wire.begin();

  // Initialise the BH1750 light sensor
  if (lightSensor.begin())
  {
    Serial.println("BH1750 initialized successfully!");
  } else {

    Serial.println("BH1750 initialization failed!");

    // Stop the program if the sensor cannot be initialised
    while (1);
  }

  // Connect to the Wi-Fi network
  connectWiFi();

  // Configure the MQTT broker and port
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);

  // Connect to the HiveMQ broker
  connectMQTT();

  Serial.println("System ready!");
}

void loop()
{
  // Check and restore the Wi-Fi connection if needed
  if (WiFi.status() != WL_CONNECTED)
    connectWiFi();

  // Check and restore the MQTT connection if needed
  if (!mqttClient.connected())
    connectMQTT();

  mqttClient.loop();

  // Read the current light level from the BH1750 sensor
  float light = lightSensor.readLightLevel();

  Serial.print("Light level: ");
  Serial.print(light);
  Serial.println(" lux");

  // Detect when the light level rises above the sunlight threshold
  if (light > lightThreshold && !sunlightOn)
  {
    // Publish the sunlight start event to the MQTT topic
    mqttClient.publish(MQTT_TOPIC, "SUNLIGHT_START");
    Serial.println("SUNLIGHT_START sent");

    // Update the state so another start message is not sent
    sunlightOn = true;
  }

  // Detect when the light level falls to or below the threshold
  else if (light <= lightThreshold && sunlightOn)
  {
    // Publish the sunlight stop event to the MQTT topic
    mqttClient.publish(MQTT_TOPIC, "SUNLIGHT_STOP");
    Serial.println("SUNLIGHT_STOP sent");

    // Update the state so a new start can be detected later
    sunlightOn = false;
  }

  delay(1000);
}
