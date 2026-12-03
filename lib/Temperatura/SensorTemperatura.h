#ifndef SENSOR_TEMPERATURA_H
#define SENSOR_TEMPERATURA_H

/* ----- DEPENDÊNCIAS ----- */
#include <DallasTemperature.h>
#include <OneWire.h>

class SensorTemperatura {
 private:
  OneWire oneWire;
  DallasTemperature sensor;
  DeviceAddress enderecoSensor = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

  uint8_t pinoOneWire;  // Pino do barramento OneWire

  float temperatura = -999.9;  // Inicia com valor padrão.

 public:
  SensorTemperatura(uint8_t pino);
  float getTemperatura();
  void begin();
};

#endif