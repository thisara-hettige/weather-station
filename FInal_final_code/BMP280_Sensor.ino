void BMPSetup(){
  Serial.println("\n--- BMP280 Sensor Test ---");

  if (!bmp.begin(BMP280_ADDRESS)) {
    Serial.println("BMP280 not found");
    while (1);
  }

  Serial.println("BMP280 detected successfully");
}

void BMPLoop(){
    // 1. Temperature (°C)
  float temperature = bmp.readTemperature();

  // 2. Pressure (hPa)
  float pressure = bmp.readPressure() / 100.0F;

  // 3. Altitude (meters, based on pressure)
  float altitude = bmp.readAltitude(SEALEVELPRESSURE_HPA);

  Serial.print("T:");
  Serial.print(temperature);

  Serial.print(",P:");
  Serial.print(pressure);

  Serial.print(",A:");
  Serial.print(altitude);


}
