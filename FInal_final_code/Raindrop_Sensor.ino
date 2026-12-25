void RaindropLoop() {
  // Read the analog value from the rain sensor
  int sensorValue = analogRead(rainSensorPin);

  // Print the raw sensor value to the Serial Monitor
  Serial.print(",Rain:");

  // Detection For Rain
  if (sensorValue < 500) {  // Adjust this threshold based on your sensor and environment
    Serial.print("Rain Detected!");
  } else {
    Serial.print("No Rain.");
  }
}