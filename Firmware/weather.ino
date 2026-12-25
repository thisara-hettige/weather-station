#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>
int T=10;

// ==== OLED CONFIG ====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ==== SENSOR PINS ====
#define DHTPIN 7
#define DHTTYPE DHT22
#define AIR_PIN A0
#define AIR_PIN2 A1
#define RAIN_PIN A2
#define UV_PIN A3

DHT dht(DHTPIN, DHTTYPE);

// ==== VARIABLES ====
float temperature_sum = 0, humidity_sum = 0;
int air_sum = 0,air_sum2 = 0, rain_sum = 0, uv_sum = 0;
float final_air_sum;

const float VOLTAGE_0 = 0.0;   // voltage at UV index 0
const float VOLTAGE_MAX = 1.0; // voltage at max UV index (~11)
const int UV_INDEX_MAX = 11;   // max UV index

void setup() {
  Serial.begin(9600);
  dht.begin();

  // ==== OLED INIT ====
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C) && 
      !display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("OLED init failed! Check wiring or I2C address.");
    while (true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Weather Station");
  display.display();
  delay(2000);
}

void loop() {
  // ==== TAKE 60 READINGS (1 PER SECOND) ====
  temperature_sum = humidity_sum = 0;
  air_sum = air_sum2 = rain_sum = uv_sum = 0;

  for (int i = 0; i < T; i++) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    int air = analogRead(AIR_PIN);
    int air2= analogRead(AIR_PIN2);
    int rain = analogRead(RAIN_PIN);
    int uv = analogRead(UV_PIN);
 

    // Only add valid readings
    if (!isnan(t) && !isnan(h)) {
      temperature_sum += t;
      humidity_sum += h;
    }
    air_sum += air;
    air_sum2 += air2;
    rain_sum += rain;
    uv_sum += uv;

    delay(1000); // 1 sec per reading
  }
  final_air_sum = air_sum*0.5 + air_sum2*0.5;
  // ==== CALCULATE AVERAGES ====
  float avg_temp = temperature_sum / T;
  float avg_hum = humidity_sum / T;
  float avg_air = final_air_sum / T;
  float avg_rain = rain_sum / T;
  float avg_uv = uv_sum / T;

  float uvIndex = (avg_uv * (5.0 / 1023.0) - VOLTAGE_0) * UV_INDEX_MAX / (VOLTAGE_MAX - VOLTAGE_0);

  // ==== DERIVE READABLE VALUES ====

  // Air quality scale (adjust thresholds as needed)
  String air_quality;
  if (avg_air < 200) air_quality = "Good";
  else if (avg_air < 400) air_quality = "Moderate";
  else if (avg_air < 600) air_quality = "Poor";
  else air_quality = "Very Poor";

  // Rain detection (adjust threshold if needed)
  String rain_status = (avg_rain < 300) ? "Yes" : "No";

  // UV index
  String uv_status;
  if (avg_uv < 45) uv_status = "Minimal";
  else if (avg_uv < 102) uv_status = "Moderate";
  else if (avg_uv < 143) uv_status = "High";
  else if (avg_uv < 205) uv_status = "High";
  else uv_status = "Extreme";

  // ==== SERIAL OUTPUT ====
  Serial.print("T:"); Serial.print(avg_temp);
  Serial.print(",H:"); Serial.print(avg_hum);
  Serial.print(",AirQuality:"); Serial.print(air_quality);
  Serial.print(",Rain:"); Serial.print(rain_status);
  Serial.print(",UV:"); Serial.print(uv_status);
  Serial.print(",UVIndex:"); Serial.println(uvIndex,0);


  // ==== OLED DISPLAY ====
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(" WEATHER STATION ");
  display.println("----------------");
  display.print("Temp: "); display.print(avg_temp); display.println(" C");
  display.print("Hum:  "); display.print(avg_hum); display.println(" %");
  display.print("Air:  "); display.println(air_quality);
  display.print("Rain: "); display.println(rain_status);
  display.print("UV:   "); display.println(uv_status);
  display.display();

  // ==== Wait 1 minute before next reading ====
  // (already waited 60s during averaging loop)
}
