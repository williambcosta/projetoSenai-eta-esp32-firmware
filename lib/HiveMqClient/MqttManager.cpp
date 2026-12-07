/*
 * Implementação do gerenciador Wi-Fi, MQTT e alertas
 *
 * Responsável por inicializar e manter a conexão Wi-Fi e MQTT (TLS) de forma
 * não bloqueante, processar mensagens recebidas por assinatura e publicar
 * telemetria e alertas da estação de tratamento.
 */

#include "MqttManager.h"

#include <WiFi.h>

// Ponteiro estático usado pelo callback da biblioteca PubSubClient
MqttManager* MqttManager::_instance = nullptr;

// Construtor: inicializa a tabela de alertas, credenciais e cliente MQTT.
MqttManager::MqttManager(const char* ssid,
                         const char* wifiSenha,
                         const char* servidor,
                         int         porta,
                         const char* usuario,
                         const char* usuarioSenha)
    : alertas{
          // {código, severidade, mensagem, ativo, enviado}
          {0,  0, "Alertas",                                                     false, false},
          {1,  2, "Tanque de Armazenamento: Falha em chaves de nível",           false, false},
          {2,  2, "Tanque de Armazenamento: Falha no sensor de temperatura",     false, false},
          {3,  2, "Tanque de Ativos: Falha em chaves de nível",                  false, false},
          {4,  2, "Tanque de Ativos: Falha no sensor de temperatura",            false, false},
          {5,  2, "Tanque Final: Falha em chaves de nível",                      false, false},
          {6,  2, "Tanque Final: Falha no sensor de temperatura",                false, false},
          {7,  2, "Tanque de Eluentes: Falha em chaves de nível",                false, false},
          {8,  1, "Tanque de Ativos: pH abaixo de 4.0",                          false, false},
          {9,  1, "Tanque de Ativos: pH acima de 8.0",                           false, false},
          {10, 1, "Tanque Final: pH abaixo de 4.0",                              false, false},
          {11, 1, "Tanque Final: pH acima de 8.0",                               false, false},
          {12, 2, "Tanque Final: Turbidez acima de 100 NTU",                     false, false},
          {13, 0, "Tanque de Armazenamento: Temperatura abaixo dos 15 graus",    false, false},
          {14, 0, "Tanque de Armazenamento: Temperatura acima dos 35 graus",     false, false},
          {15, 0, "Tanque de Ativos: Temperatura abaixo dos 15 graus",           false, false},
          {16, 0, "Tanque de Ativos: Temperatura acima dos 35 graus",            false, false},
          {17, 0, "Tanque Final: Temperatura abaixo dos 15 graus",               false, false},
          {18, 0, "Tanque Final: Temperatura acima dos 35 graus",                false, false},
          {19, 1, "Impossível Ligar PM1: Tanque inicial em nível baixo",         false, false},
          {20, 1, "Impossível Ligar PM1: Tanque de ativos em nível alto",        false, false},
          {21, 1, "Impossível Ligar PM2: Nenhuma solenoide acionada",            false, false},
          {22, 1, "Impossível Ligar PM2: Ambas as solenoides estão acionadas",   false, false},
          {23, 1, "Impossível Ligar PM2: Tanque de efluentes em nível alto",     false, false},
          {24, 1, "Impossível Ligar PM2: Tanque final em nível alto",            false, false},
          {25, 1, "Impossível Ligar PM3: Tanque de armazenamento em nível alto", false, false},
          {26, 1, "Impossível Ligar PM3: Tanque de efluentes em nível baixo",    false, false},
          {27, 1, "Impossível Ligar SV1: Solenoide SV2 ligada",                  false, false},
          {28, 1, "Impossível Ligar SV2: Solenoide SV1 ligada",                  false, false}
} {
  wifi_ssid     = ssid;
  wifi_senha    = wifiSenha;
  mqtt_servidor = servidor;
  mqtt_porta    = porta;
  mqtt_usuario  = usuario;
  mqtt_senha    = usuarioSenha;

  client.setClient(espClient);  // Associa o cliente TLS ao cliente MQTT
  client.setKeepAlive(30);      // Define keep-alive de 30 s para detecção de queda
  _instance = this;             // Registra a instância atual para o callback estático
}

// Inicia a conexão Wi-Fi de forma não bloqueante caso ainda não esteja conectado.
void MqttManager::setupWifi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("\nIniciando conexão Wi-Fi em ");
  Serial.println(wifi_ssid);
  WiFi.begin(wifi_ssid, wifi_senha);
}

// Realiza uma única tentativa de reconexão ao Wi-Fi e ao broker MQTT (não bloqueante).
void MqttManager::reconnect() {
  // Garante a conexão Wi-Fi antes de tentar conectar ao broker MQTT.
  if (WiFi.status() != WL_CONNECTED) {
    setupWifi();
    return;  // Retorna imediatamente para não bloquear a malha principal
  }

  // Com o Wi-Fi conectado, tenta estabelecer a sessão com o broker MQTT.
  if (!client.connected()) {
    String clientId = "ESP32-ETA-" + String((uint32_t)ESP.getEfuseMac(), HEX);  // ID único via MAC
    Serial.println("\nTentando conexão MQTT com HiveMQ...");

    if (client.connect(clientId.c_str(), mqtt_usuario, mqtt_senha)) {
      Serial.println("Conectado!");

      // Reassina o tópico de comandos após conectar ao broker.
      if (mqtt_topico_comandos != nullptr) {
        client.subscribe(mqtt_topico_comandos);
      }
    } else {
      Serial.print("Falha: ");
      Serial.println(client.state());
    }
  }
}

// Configura os tópicos iniciais, inicia o Wi-Fi e prepara o cliente MQTT.
void MqttManager::begin(const char* topicoComandos, const char* topicoTelemetria, const char* topicoAlertas) {
  mqtt_topico_comandos   = topicoComandos;
  mqtt_topico_telemetria = topicoTelemetria;
  mqtt_topico_alertas    = topicoAlertas;

  setupWifi();                                    // Inicia a conexão Wi-Fi

  espClient.setInsecure();                        // Aceita o certificado TLS sem validação de CA
  client.setServer(mqtt_servidor, mqtt_porta);    // Define o endereço e a porta do broker
  client.setCallback(MqttManager::mqttCallback);  // Registra o callback de mensagens recebidas
  client.setBufferSize(1024);                     // Amplia o buffer interno para payloads maiores
}

// Callback estático da PubSubClient; encaminha a mensagem para a instância ativa.
void MqttManager::mqttCallback(char* topico, byte* mensagem, unsigned int tamanho) {
  if (_instance != nullptr) {
    _instance->handleMsg(topico, mensagem, tamanho);
  }
}

// Copia o payload recebido para o buffer interno e sinaliza chegada de nova mensagem.
void MqttManager::handleMsg(char* topico, byte* mensagem, unsigned int tamanho) {
  snprintf(msgAtual, tamanho + 1, "%s", mensagem);

  Serial.printf("\n[MqttManager - handleMsg] Mensagem recebida no [%s]: %s\n", topico, msgAtual);
  novaMsg = true;
}

// Mantém a conexão MQTT ativa, gerencia reconexões e indica se há nova mensagem.
bool MqttManager::handle() {
  if (client.connected()) {
    client.loop();
  } else {
    // Aguarda o intervalo configurado antes de tentar nova reconexão.
    unsigned long agora = millis();
    if (agora - ultimoIntervaloReconexao >= intervaloReconexao) {
      ultimoIntervaloReconexao = agora;
      reconnect();
    }
  }

  if (novaMsg) {
    novaMsg = false;
    return true;
  }

  return false;
}

// Publica uma mensagem no tópico correspondente ao identificador informado (TOPICO_*).
bool MqttManager::publish(uint8_t topico, const char* mensagem) {
  if (!client.connected()) return false;

  // Seleciona o tópico de destino com base no identificador informado.
  const char* topicoSelecionado = (topico == TOPICO_TELEMETRIA) ? mqtt_topico_telemetria
                                  : (topico == TOPICO_COMANDOS) ? mqtt_topico_comandos
                                                                : mqtt_topico_alertas;

  // Protege contra ponteiro nulo caso o tópico não tenha sido definido.
  if (topicoSelecionado == nullptr) return false;

  if (client.publish(topicoSelecionado, mensagem)) {
    Serial.println("\nMensagem publicada");
    Serial.print("Topico: ");
    Serial.println(topicoSelecionado);
    Serial.print("Mensagem:");
    Serial.println(mensagem);
    return true;
  }

  return false;
}

// Retorna true se o cliente MQTT estiver conectado ao broker.
bool MqttManager::isConnected() { return client.connected(); }

// Ativa o alerta correspondente ao código informado, caso ainda esteja inativo.
void MqttManager::ativarAlerta(int codigoAlerta) {
  if (!alertas[codigoAlerta].ativo) {
    alertas[codigoAlerta].ativo = true;
  }
}

// Desativa o alerta informado e limpa o estado de envio para permitir novo disparo futuro.
void MqttManager::desativarAlerta(int codigoAlerta) {
  alertas[codigoAlerta].ativo   = false;
  alertas[codigoAlerta].enviado = false;
}

// Publica todos os alertas ativos ainda não enviados (ou todos, se forcarReenvio = true).
bool MqttManager::publicarMensagensAlerta(bool forcarReenvio) {
  for (int i = 0; i < sizeof(alertas) / sizeof(alertas[0]); i++) {
    if (alertas[i].ativo && (!alertas[i].enviado || forcarReenvio)) {
      // Formata o alerta no padrão "<codigo>;<severidade>;<mensagem>".
      snprintf(bufferMsgAlerta, sizeof(bufferMsgAlerta), "%d;%d;%s", alertas[i].codigo, alertas[i].severidade,
               alertas[i].mensagem);

      if (!publish(TOPICO_ALERTAS, bufferMsgAlerta)) {
        return false;  // Interrompe caso ocorra falha na publicação
      }

      alertas[i].enviado = true;  // Marca o alerta como já enviado
    }
  }

  return true;
}
