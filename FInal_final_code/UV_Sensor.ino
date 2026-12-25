void UVSetup() {
  Serial.println("GUVA-S12SD UV Sensor Initialized with Averaging");
}

void UVLoop() {
  // 1. Collect multiple samples
  long totalUVSensorValue = 0;  // Use 'long' to prevent overflow when summing

  for (int i = 0; i < numSamples; i++) {
    totalUVSensorValue += analogRead(UVSensorPin);
    // Optional small delay to allow voltage stabilization between reads
    delay(5);
  }

  // 2. Calculate the average raw value (0-1023)
  float avgUVSensorValue = (float)totalUVSensorValue / numSamples;



  // Convert the average raw value to voltage (Volts)
  // formula: voltage = (avgUVSensorValue / 1024.0) * VREF
  float outputVoltage = (float)avgUVSensorValue / 1024.0 * VREF;

  // Convert the voltage to the UV Index (UVI)N
  // Common approximation: 0.1V corresponds to 1 UVI (100mV/UVI)
  float UVIndex = outputVoltage / 0.1;

  // ------------------------------------

  // Print the results to the Serial Monitor
  Serial.print(",UVI:");
  Serial.print(UVIndex, 0);


  String uv_status;
  if (avgUVSensorValue < 45) uv_status = "Low";
  else if (avgUVSensorValue < 102) uv_status = "Moderate";
  else if (avgUVSensorValue < 143) uv_status = "High";
  else if (avgUVSensorValue < 205) uv_status = "Very High";
  else uv_status = "Extreme";

  // ------------------------------------

  // Print the results to the Serial Monitor
  Serial.print(",UVStatus:");
  Serial.println(uv_status);
}