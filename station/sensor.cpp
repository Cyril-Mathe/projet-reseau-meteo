#include "sensor.h"
#include <DHT.h>
#include "pins.h"

DHT dht(DHT_PIN, DHT22);

float roundToTenth(float value) {
  return roundf(value * 10) / 10;
}

void setupSensor() {
  dht.begin();
}

Reading readSensor() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  Reading reading;
  reading.valid = !isnan(temperature) && !isnan(humidity) &&
                  temperature >= -20 && temperature <= 60 && humidity >= 0 && humidity <= 100;
  reading.temperatureC = roundToTenth(temperature);
  reading.humidityPct = roundToTenth(humidity);
  return reading;
}
