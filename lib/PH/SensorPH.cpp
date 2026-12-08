/*
 * Classe responsável por ler o sinal analógico do módulo de pH, calcular a média de
 * múltiplas amostras e converter o valor ADC obtido em pH.
 *
 * 1. Calibração de offset (ponto neutro):
 *    Antes de usar o sensor, conecte o pino central do conector BNC à sua
 *    blindagem externa (curto-circuito). Isso força a saída do módulo para um
 *    valor fixo próximo de 2,5 V (equivalente ao pH neutro = 7,0). Ajuste o
 *    trimpot do módulo até atingir aproximadamente 2,5 V.
 *
 * 2. Calibração com soluções tampão:
 *    Para maior precisão, meça as leituras analógicas (ADC) em soluções tampão
 *    ácida (pH 4), neutra (pH 7) e alcalina (pH 10) e informe esses valores ao
 *    instanciar a classe SensorPH.
 *
 * 3. Proteção de tensão no ESP32:
 *    Utilize um divisor resistivo na saída do módulo para garantir que a
 *    tensão máxima aplicada ao pino analógico não ultrapasse 3,3 V (tensão
 *    máxima esperada pelo ESP32, próxima ao pH 0).
 *
 * 4. Cálculo do pH por trechos (slopes separados):
 *    Como o sensor E201-C possui curva de resposta não linear nos extremos, o
 *    cálculo usa dois slopes a partir do ponto neutro (pH 7,0): um para a
 *    faixa ácida e outro para a faixa alcalina, definidos com base nas leituras
 *    de referência das soluções tampão.
 */

#include "SensorPH.h"

#include <Arduino.h>

// Construtor padrão: define apenas o pino do sensor e mantém a calibração padrão.
SensorPH::SensorPH(uint8_t pinoPH) { this->pinoPH = pinoPH; }

// Construtor completo: configura o pino, a quantidade de amostras e os pontos de calibração.
SensorPH::SensorPH(uint8_t  pinoPH,
                   uint16_t amostras,
                   float    valorPhAcido,
                   float    adcPhAcido,
                   float    adcPhNeutro,
                   float    valorPhAlcalino,
                   float    adcPhAlcalino)
    : SensorPH(pinoPH) {
  this->amostras        = amostras;
  this->valorPhAcido    = valorPhAcido;
  this->adcPhAcido      = adcPhAcido;
  this->adcPhNeutro     = adcPhNeutro;
  this->valorPhAlcalino = valorPhAlcalino;
  this->adcPhAlcalino   = adcPhAlcalino;
}

// Realiza a leitura do sensor por amostragem, calcula a média e atualiza o valor de pH.
void SensorPH::calculaPH() {
  float adcRecebido = 0.0f;  // Valor instantâneo lido no pino analógico do ESP32
  float somatoria   = 0.0f;  // Acumulador das leituras para o cálculo da média
  float slope       = 0.0f;  // Inclinação da reta de conversão (ácida ou alcalina)

  // Executa várias leituras consecutivas para reduzir ruídos e estabilizar a medição.
  for (uint16_t i = 0; i < amostras; i++) {
    adcRecebido  = analogRead(pinoPH);  // Lê o valor bruto do ADC no pino do sensor
    somatoria   += adcRecebido;         // Soma a leitura atual ao total acumulado
    delay(2);                           // Pausa de 1 ms para estabilização entre leituras
  }

  // Calcula a média aritmética das leituras coletadas.
  float leituraMedia = somatoria / amostras;

  // Exibe a leitura média no monitor serial para depuração e calibração.
  Serial.print("\n[SensorPH - calculaPH] Leitura média do sensor de ph no pino ");
  Serial.print(pinoPH);
  Serial.print(": ");
  Serial.println(leituraMedia);

  // Determina o slope conforme a faixa da leitura média em relação ao ADC neutro
  // (neste módulo, valores abaixo de adcPhNeutro representam soluções alcalinas).
  if (leituraMedia < adcPhNeutro) {
    // Faixa alcalina (pH > 7,0)
    slope = (valorPhAlcalino - 7.0f) / (adcPhAlcalino - adcPhNeutro);
  } else {
    // Faixa ácida ou neutra (pH <= 7,0)
    slope = (7.0f - valorPhAcido) / (adcPhNeutro - adcPhAcido);
  }

  // Calcula o pH final aplicando a equação da reta a partir do ponto neutro.
  ph = 7.0f + (slope * (leituraMedia - adcPhNeutro));
}

// Atualiza a leitura do sensor e retorna o valor de pH calculado.
float SensorPH::getPH() {
  calculaPH();
  return ph;
}