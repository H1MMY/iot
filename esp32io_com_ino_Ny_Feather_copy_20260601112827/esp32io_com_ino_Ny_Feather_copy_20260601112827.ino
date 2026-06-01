#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <Adafruit_BMP280.h>

const char* ssid = "SSIS_IOT";
const char* password = "hRBjs7Ye";
const char* serverName = "https://24joel.ssis.nu/IoT/api.php";
String apiKeyValue = "tPmAT5Ab3j7F9";
String sensorName = "ESP32_Sensor";
String sensorLocation = "Office";

#define BMP_CS   10
#define BMP_MOSI 11
#define BMP_MISO 12
#define BMP_SCK  13
Adafruit_BMP280 bmp(BMP_CS, BMP_MOSI, BMP_MISO, BMP_SCK);

#define MOISTURE_PIN A3
#define TRIG_PIN 9
#define ECHO_PIN 6
#define DETECTION_DISTANCE 50

#define IN1 A4
#define IN2 A5

bool personPresent = false;
bool lastPersonState = false;
long distanceCm = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Ansluter till WiFi");
  while(WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Ansluten med IP: ");
  Serial.println(WiFi.localIP());

  if (!bmp.begin()) {
    Serial.println("Hittar inte BMP280!");
    while (1);
  }
  Serial.println("BMP280 hittad");

  pinMode(MOISTURE_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

long readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  return duration * 0.034 / 2;
}

void styrFläkt(bool on) {
  if (on) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    Serial.println("Fläkt: ON");
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    Serial.println("Fläkt: OFF");
  }
}

void loop() {
  float temp = bmp.readTemperature();
  float press = bmp.readPressure() / 100.0;

  int moistureRaw = analogRead(MOISTURE_PIN);
  float moisturePercent = moistureRaw / 4095.0 * 100.0;

  distanceCm = readUltrasonicDistance();
  personPresent = (distanceCm > 0 && distanceCm <= DETECTION_DISTANCE);

  // Bestam event baserat pa forandring
  String event = "none";
  if (personPresent && !lastPersonState) {
    event = "intrade";
    Serial.println("EVENT: Intrade detekterat");
  } else if (!personPresent && lastPersonState) {
    event = "uttrade";
    Serial.println("EVENT: Uttrade detekterat");
  }
  lastPersonState = personPresent;

  styrFläkt(personPresent);

  Serial.print("Temp: "); Serial.print(temp); Serial.println(" C");
  Serial.print("Tryck: "); Serial.print(press); Serial.println(" hPa");
  Serial.print("Fukt (raw): "); Serial.print(moistureRaw);
  Serial.print(" -> "); Serial.print(moisturePercent); Serial.println(" %");
  Serial.print("Avstand: "); Serial.print(distanceCm); Serial.println(" cm");
  Serial.print("Person inom 50 cm: "); Serial.println(personPresent ? "Ja" : "Nej");
  Serial.print("Fläkt: "); Serial.println(personPresent ? "ON" : "OFF");
  Serial.println("------");

  if(WiFi.status() == WL_CONNECTED){
    WiFiClientSecure *client = new WiFiClientSecure;
    client->setInsecure();
    HTTPClient https;
    https.begin(*client, serverName);
    https.addHeader("Content-Type", "application/json");

    String httpRequestData = "{\"api_key\":\"" + apiKeyValue + "\"," +
                             "\"sensor\":\"" + sensorName + "\"," +
                             "\"location\":\"" + sensorLocation + "\"," +
                             "\"temp\":" + String(temp,2) + "," +
                             "\"tryck\":" + String(press,2) + "," +
                             "\"humidity\":" + String(moisturePercent,1) + "," +
                             "\"ultraljud\":" + String(distanceCm) + "," +
                             "\"event\":\"" + event + "\"}";

    int httpResponseCode = https.POST(httpRequestData);
    if(httpResponseCode > 0){
      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }
    https.end();
    delete client;
  } else {
    Serial.println("WiFi disconnected");
  }

  delay(1000);
}