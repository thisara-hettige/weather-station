void MQ2Loop(){
  MQ2sensorValue = analogRead(MQ2gasPin); // Read the analog value from the sensor

  Serial.print(",MQ2:");
  Serial.print(MQ2sensorValue);      // Print the value to the Serial Monitor
}