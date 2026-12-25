/*
Summary of all input pins of each sensors

-----MQ7-------
Analog out: Arduino Pin A0

-----MQ2-----
Analog out: Arduino Pin A1

-----Raindrop-----
Analog out: Arduino Pin A2

-----UV--------
Analog out: Arduino Pin A3

------BMP280------
SCL: Arduino Pin A5
SDA: Arduino Pin A4

-----DHT22------
Digital Out: Arduino Pin 7
*/

const int MQ7gasPin = A0; 
const int MQ2gasPin = A1;
const int rainSensorPin = A2; 
#define DHTPIN 7
const int UVSensorPin = A3;

#include <Wire.h> //I2C communication
#include <Adafruit_Sensor.h> //
#include <Adafruit_BMP280.h>   // <-- Correct library for BMP280

#define BMP280_ADDRESS 0x76    // I2C address (try 0x77 if 0x76 fails)
#define SEALEVELPRESSURE_HPA 1013.25

//-------------For MQ7 Sensor----------------------
#include <math.h> // Include for log10() and pow()

#define R_LOAD 10.0        // Must match the value used for R0 calculation
#define R0_VALUE 10.54     // *** Replace with your actual calculated R0 from Step 1 (in kOhms) ***

// LPG Calibration Curve Points: {b_val, m_val} derived from Log-Log plot (Y = mX + b)
// USing simplified form: log(PPM) = m * log(Rs/Ro) + b
float LPG_Curve[2] = {2.3, -0.45}; // {Y_intercept, Slope}

// Function to calculate Rs/R0 Ratio
float calculateRatio() {
  int raw_adc = analogRead(MQ7gasPin);
  float V_out = (float)raw_adc * (5.0 / 1024.0); 
  // Calculate Rs (in kOhms)
  float R_s = ((5.0 - V_out) / V_out) * R_LOAD; 
  
  return R_s / R0_VALUE; // Return the Rs/R0 ratio
}

// Function to calculate PPM using the logarithmic formula
float getPPM(float rs_ro_ratio, float curve[2]) {
  // log(PPM) = (log(Rs/Ro) - b) / m
  // PPM = 10^(((log10(Rs/Ro)) - Y_intercept) / Slope)
  float log_ratio = log10(rs_ro_ratio);
  float log_ppm = (log_ratio - curve[0]) / curve[1];
  return pow(10, log_ppm); 
}

//-------------For MQ2 Sensor----------------------
int MQ2sensorValue = 0;  // Variable to store the sensor reading


//-------------For Raindrop Sensor----------------------


//-------------For DHT22 Sensor----------------------
#include <DHT.h> // Include the DHT sensor library
#define DHTTYPE DHT22 // Define the sensor type (DHT11, DHT22, or AM2302)

DHT dht(DHTPIN, DHTTYPE); // Initialize DHT sensor


//-------------For BMP280 Sensor----------------------
Adafruit_BMP280 bmp;           // Create BMP280 object (I2C mode)


//-------------For UV Sensor----------------------
const int numSamples = 10; // Set the number of samples to take for averaging
const float VREF = 5.0; // Voltage reference is usually 5.0V for Arduino Uno

void setup() {
  Serial.begin(9600);
  BMPSetup();
  DHTSetup();
  UVSetup();
  delay(2000);
}

void loop() {
  BMPLoop();
  MQ7Loop();
  MQ2Loop();
  RaindropLoop();
  DHTLoop();
  UVLoop();
  delay(5000);
}
