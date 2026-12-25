void MQ7Loop(){
    float rs_ro = calculateRatio();
    float ppm_lpg = getPPM(rs_ro, LPG_Curve);

  Serial.print(",MQ7:");
  Serial.print(ppm_lpg);
}