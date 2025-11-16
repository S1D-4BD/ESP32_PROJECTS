#define BLYNK_TEMPLATE_ID   "TMPL259qd7vLs"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN    "xMIOmLpZmSmxl0L0UwfcKO8UAXL06FwW"



#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//humidity+temp capt
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define OLED_SDA 8
#define OLED_SCL 9

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

//wifi setup
char ssid[] = "SMG";
char pass[] = "Digotico";

BlynkTimer timer;

float lastHumi = NAN;    // dernière humidité lue (pour l'OLED)
float lastTempC = NAN;   // dernière temperature lue (pour l'OLED)

// OLED : affiche humidité + température
void updateDisplay() {
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(SSD1306_WHITE);

  // Ligne 1 : Humidite
  oled.setCursor(0, 0);
  oled.print("Hum:");
  if (isnan(lastHumi)) {
    oled.println("--");
  } else {
    oled.print(" ");
    oled.print(lastHumi, 1); // 1 chiffre apres la virgule
    oled.println("%");
  }

  // Ligne 2 : Temperature
  oled.setCursor(0, 32); // deuxieme "ligne" (64px de haut / taille 2 = 32px par ligne)
  oled.print("Tmp:");
  if (isnan(lastTempC)) {
    oled.println("--");
  } else {
    oled.print(" ");
    oled.print(lastTempC, 1); // 1 chiffre apres la virgule
    oled.println("C");
  }

  oled.display();
}

//reading temps +humidity
void sendSensor() {
  float humi  = dht.readHumidity();
  float tempC = dht.readTemperature();  // temp en C pour Blynk et OLED

  if (isnan(humi) || isnan(tempC)) {
    Serial.println("ERROR IN READING");
    return;
  }
  lastHumi  = humi;   //ecraser dernier lecture avec la new lecture
  lastTempC = tempC;

  //debug
  Serial.print("Humidity: ");
  Serial.print(humi);
  Serial.print("%  |  Temp: ");
  Serial.print(tempC);
  Serial.println("C");

  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, humi);  //SENDING DATA FLOW TO BLYNK (humidite)
    Blynk.virtualWrite(V1, tempC); //SENDING DATA FLOW TO BLYNK (temperature)
  }

  updateDisplay(); // mettre humidite + temperature a jour sur l'OLED
}

void setup() {
  Serial.begin(115200);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);  // adapte ici si besoin
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
  } else {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);
    oled.println("INIT: ");
    oled.display();
  }

  dht.begin(); //reading temps

  Serial.print("CONNEXION EN COURS ");
  Serial.println(ssid);
  WiFi.begin(ssid, pass);

  //maybe jv tester WiFi.setTxPower(WIFI_POWER_13dBm);

  while (WiFi.status() != WL_CONNECTED) { //loop while not connected try
    delay(1000);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connecte, IP = ");
  Serial.println(WiFi.localIP());

  //CONNECTING TO BLYNK
  Blynk.config(BLYNK_AUTH_TOKEN);
  Serial.println("CONNEXION BLYNK");
  if (Blynk.connect(5000)) {
    Serial.println("Blynk connecte");
  } else {
    Serial.println("Blynk error");
  }

  timer.setInterval(2000L, sendSensor); // DHT toutes les 2 sec
}

void loop() {

  if (Blynk.connected()) {
    Blynk.run();
  } else {
    static unsigned long lastAttempt = 0;
    unsigned long now = millis();
    if (now - lastAttempt > 10000) {
      Serial.println("RECONNECTION BLYNK");
      Blynk.connect(5000);
      lastAttempt = now;
    }
  }

  timer.run();
}