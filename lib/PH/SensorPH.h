#ifndef SENSOR_PH_H
#define SENSOR_PH_H

#include <stdint.h>

/*
 * Interface da classe de leitura e calibração de pH (sensor E201-C).
 *
 * Responsável por ler o sinal analógico do sensor de pH conectado ao ESP32,
 * calcular a média das amostras e converter o valor ADC em pH com base nos
 * pontos de calibração (ácido, neutro e alcalino).
 */
class SensorPH {
 private:
  // Configuração do pino e amostragem
  uint8_t  pinoPH   = 16;   // Pino analógico conectado ao sensor de pH
  uint16_t amostras = 100;  // Quantidade de leituras para o cálculo da média

  // Última medição realizada
  float ph = 7.0f;  // Valor de pH resultante da última leitura

  // Valores de referência das soluções tampão
  float valorPhAcido    = 4.0f;   // pH de referência da solução tampão ácida
  float valorPhAlcalino = 10.0f;  // pH de referência da solução tampão alcalina

  // Leituras ADC medidas na calibração com soluções tampão
  float adcPhAcido    = 3705.5f;  // Leitura ADC obtida na solução tampão ácida
  float adcPhNeutro   = 3105.0f;  // Leitura ADC obtida na solução tampão neutra
  float adcPhAlcalino = 2684.0f;  // Leitura ADC obtida na solução tampão alcalina

  // Lê o sensor por amostragem, calcula a média e atualiza o valor de pH.
  void calculaPH();

 public:
  // Construtor padrão: define apenas o pino do sensor e mantém a calibração padrão.
  SensorPH(uint8_t pinoPH);

  // Construtor completo: configura pino, amostras e pontos de calibração.
  SensorPH(uint8_t  pinoPH,
           uint16_t amostras,
           float    valorPhAcido,
           float    adcPhAcido,
           float    adcPhNeutro,
           float    valorPhAlcalino,
           float    adcPhAlcalino);

  // Atualiza a medição e retorna o valor de pH calculado.
  float getPH();
};

#endif