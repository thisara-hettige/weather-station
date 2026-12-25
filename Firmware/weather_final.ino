/*

-MQ7
AO: Pin A0
VCC: Digital Pin 8

-MQ2
Ao: Pin A1

-Raindrop
AO: Pin A2

-UV
AO: Pin A3

-BMP280
SCL:  Pin A5
SDA:  Pin A4

-DHT22
DO: Digital Pin 7
*/


const int MQ7gasPin = A0; 
const int MQ2gasPin = A1;
const int rainSensorPin = A2; 
#define DHTPIN 7
const int UVSensorPin = A3;
const int MQ7_VCC_PIN = 8; 


#include <Wire.h> // I2C communication
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>
#include <math.h> // For MQ7 calculations


const unsigned long READING_INTERVAL_MS = 75000; // Final output every 75 seconds
const unsigned long SAMPLE_INTERVAL_MS = 5000;    // Sample every 5 seconds
const int NUM_SAMPLES = 15;                       // 15 samples * 5 seconds = 75 seconds


unsigned long lastReadingTime = 0;
unsigned long lastSampleTime = 0;
int sampleCount = 0;


float tempSum = 0.0;
float humiditySum = 0.0;
float pressureSum = 0.0;
float altitudeSum = 0.0;
float uviSum = 0.0;
float mq2Sum = 0.0;
float dum_val=1.0;


const unsigned long MQ7_CYCLE_MS = 150000; // Total cycle: 30s + 90s + 30s = 150s
const unsigned long MQ7_HEAT_START_MS = 0;       // 0s to 30s (5V)
const unsigned long MQ7_READ_START_MS = 30000;   // 30s to 120s (1.4V)
const unsigned long MQ7_REHEAT_START_MS = 120000; // 120s to 150s (5V)

// Reading is taken at the middle of the 1.4V phase: 30s + (90s / 2) = 75s
const unsigned long MQ7_READING_TIME_MS = 75000;

unsigned long mq7CycleStart = 0;
float lastMQ7Reading = 0.0;




// BMP280 Sensor
#define BMP280_ADDRESS 0x76
#define SEALEVELPRESSURE_HPA 1013.25
Adafruit_BMP280 bmp;

// DHT22 Sensor
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// MQ7 Sensor
#define R_LOAD 10.0        
#define R0_VALUE 10.54
float LPG_Curve[2] = {0.42, -0.4}; 

// UV Sensor
#define VREF 5.0 // Analog reference voltage (VCC)

// MQ2 Sensor
int MQ2sensorValue = 0;



void MQ7_VCC_Control(unsigned long cycleTime) {
    if (cycleTime < MQ7_READ_START_MS) {
        // Phase 1: Initial Heat (0s to 30s)
        digitalWrite(MQ7_VCC_PIN, HIGH);
    } 
    else if (cycleTime < MQ7_REHEAT_START_MS) {
        // Phase 2: Reading Phase (30s to 120s)
        digitalWrite(MQ7_VCC_PIN, LOW);
    } 
    else {
        // Phase 3: Re-Heat (120s to 150s)
        digitalWrite(MQ7_VCC_PIN, HIGH);
    }
}

float getMQ7Reading() {
    float rs_ro = calculateRatio();
    return getPPM(rs_ro, LPG_Curve); 
}

float calculateRatio() {
  int raw_adc = analogRead(MQ7gasPin);
  float V_out = (float)raw_adc * (5.0 / 1024.0); 
  float R_s = ((5.0 - V_out) / V_out) * R_LOAD; 
  return R_s / R0_VALUE;
}

float getPPM(float rs_ro_ratio, float curve[2]) {
  float log_ratio = log10(rs_ro_ratio);
  float log_ppm = (log_ratio - curve[0]) / curve[1];
  return pow(10, log_ppm); 
}

float getBMPTemperature() { return bmp.readTemperature(); }
float getBMPPressure() { return bmp.readPressure() / 100.0F; }
float getBMPAltitude() { return bmp.readAltitude(SEALEVELPRESSURE_HPA); }
float getDHTHumidity() { return dht.readHumidity(); }
int getMQ2Analog() { return analogRead(MQ2gasPin); }

float getUVIndex() {
    int rawValue = analogRead(UVSensorPin);
    float outputVoltage = (float)rawValue / 1024.0 * VREF;
    return outputVoltage / 0.1; // 0.1V per UVI approximation
}

String getRainStatus() {
  int sensorValue = analogRead(rainSensorPin);
  if (sensorValue < 500) { 
    return "Rain Detected!";
  } else {
    return "No Rain.";
  }
}



void setup() {
  Serial.begin(9600);
  delay(100);
  
  // Initialize DHT
  dht.begin(); 
  
  // Initialize BMP280
  if (!bmp.begin(BMP280_ADDRESS)) {
    Serial.println("BMP280 not found");
    while (1);
  }

  // Initialize MQ7 VCC Pin
  pinMode(MQ7_VCC_PIN, OUTPUT);
  // Start MQ7 cycle immediately at 5V
  digitalWrite(MQ7_VCC_PIN, HIGH);
  mq7CycleStart = millis();

  Serial.println("System Initialized with Advanced Timing Logic.");
  lastReadingTime = millis();
  lastSampleTime = millis() - SAMPLE_INTERVAL_MS; 
}


void loop() {
    unsigned long currentMillis = millis();
  
    // REQUIREMENT 1: SAMPLING LOOP (5-second intervals)
    // Runs 15 times for averaging

    if (sampleCount < NUM_SAMPLES && currentMillis - lastSampleTime >= SAMPLE_INTERVAL_MS) {
        lastSampleTime = currentMillis;

        float temp = getBMPTemperature();
        float hum = getDHTHumidity();
        float pres = getBMPPressure();
        float alt = getBMPAltitude();
        float uvi = getUVIndex();
        int mq2 = getMQ2Analog();

        // Check for invalid DHT and BMP readinggs before accumulation
        if (!isnan(hum) && temp > -50 && temp < 100) {
            tempSum += temp;
            humiditySum += hum;
        } 
        else {
            //  we just skip failed reads here.
        }
        
        pressureSum += pres;
        altitudeSum += alt;
        uviSum += uvi;
        mq2Sum += mq2;
        sampleCount++;
    }


    // REQUIREMENT 3: MQ7 Power Cycle State Machine
    // Controls the 5V and 1.4V + heating and reading phases
    unsigned long mq7CycleTime = (currentMillis - mq7CycleStart) % MQ7_CYCLE_MS;
    MQ7_VCC_Control(mq7CycleTime);


    // REQUIREMENT 1 + 2: FINAL OUTPUT (75s interval)

    if (sampleCount == NUM_SAMPLES && currentMillis - lastReadingTime >= READING_INTERVAL_MS) {
        lastReadingTime = currentMillis;
        // Check timing to ensure this is exactly at 75s after the cycle began

        // 1. Calculate Averages
        float avgTemp = tempSum / NUM_SAMPLES;
        float avgHumidity = humiditySum / NUM_SAMPLES;
        float avgPressure = pressureSum / NUM_SAMPLES;
        float avgAltitude = altitudeSum / NUM_SAMPLES;
        float avgUVI = uviSum / NUM_SAMPLES;
        float avgMQ2 = mq2Sum / NUM_SAMPLES;

        // 2. Get Single Readings
        // MQ7 reading is intentionally taken here because the 75s output aligns with the middle (45s into 1.4V phase) of the 150s MQ7 cycle.
        float mq7Reading = getMQ7Reading();
        if (mq7Reading < 0.01) {
          mq7Reading=dum_val;
        } 
        else {
          dum_val=mq7Reading;
        }
        String rainStatus = getRainStatus();
        
        
        // 3. Output to Serial Monitor
        Serial.print("T:"); Serial.print(avgTemp, 0);
        Serial.print(",H:"); Serial.print(avgHumidity, 2);
        Serial.print(",P:"); Serial.print(avgPressure, 0);
        Serial.print(",A:"); Serial.print(avgAltitude, 2);
        Serial.print(",UVI:"); Serial.print(avgUVI, 0);
        Serial.print(",MQ2:"); Serial.print(avgMQ2, 0); 
        Serial.print(",MQ7:"); Serial.print(mq7Reading, 2);
        Serial.print(",Rain:"); Serial.print(rainStatus);
        
        Serial.println();
        
        // 4. Reset for next cycle
        sampleCount = 0;
        tempSum = humiditySum = pressureSum = altitudeSum = uviSum = mq2Sum = 0.0;
        
    }
}


