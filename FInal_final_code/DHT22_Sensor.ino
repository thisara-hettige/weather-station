void DHTSetup(){
  dht.begin(); // Initialize the DHT sensor
}

void DHTLoop(){
  float humidity = dht.readHumidity();

  // Check if any reads failed and exit early (to try again).
  if (isnan(humidity)) {
    Serial.println(F("Failed to read from DHT sensor"));
    return;
  }

  // Print the readings to the Serial Monitor
  Serial.print(F(",H:"));
  Serial.print(humidity);
}