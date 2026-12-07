#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <PubSubClient.h>
#include <WiFiClientSecure.h>

/*
 * Gerenciador de conexão Wi-Fi, MQTT (HiveMQ Cloud) e alertas.
 *
 * Centraliza a conexão Wi-Fi, a comunicação TLS com o broker MQTT, a
 * assinatura/publicação de tópicos e o controle de envio de alertas.
 *
 * Uso esperado:
 * - Instanciar informando credenciais Wi-Fi, servidor, porta e usuário MQTT.
 * - Chamar begin() no setup() com os tópicos desejados.
 * - Chamar handle() continuamente no loop() para manter a conexão ativa e
 *   processar mensagens recebidas.
 */

// Identificadores dos tópicos utilizados em publish()
#define TOPICO_TELEMETRIA 1  // Tópico de envio de telemetria
#define TOPICO_COMANDOS   2  // Tópico de recebimento de comandos
#define TOPICO_ALERTAS    3  // Tópico de envio de alertas

class MqttManager {
 private:
  // Estrutura que representa um alerta do sistema e seu estado de envio
  struct Alerta {
    const int   codigo;      // Código numérico identificador do alerta
    const int   severidade;  // Nível de severidade: 0 = Baixa, 1 = Média, 2 = Alta
    const char* mensagem;    // Descrição textual do problema ou evento
    bool        ativo;       // Indica se o alerta está ativo no momento
    bool        enviado;     // Evita reenvio enquanto o alerta permanecer ativo
  };

  // Credenciais Wi-Fi e parâmetros do broker MQTT
  const char* wifi_ssid;      // SSID da rede Wi-Fi
  const char* wifi_senha;     // Senha da rede Wi-Fi
  const char* mqtt_servidor;  // Endereço do broker MQTT
  int         mqtt_porta;     // Porta do broker MQTT
  const char* mqtt_usuario;   // Usuário para autenticação MQTT
  const char* mqtt_senha;     // Senha para autenticação MQTT

  // Tópicos MQTT configurados
  const char* mqtt_topico_telemetria = nullptr;  // Tópico para envio de telemetria
  const char* mqtt_topico_comandos   = nullptr;  // Tópico para recebimento de comandos
  const char* mqtt_topico_alertas    = nullptr;  // Tópico para envio de alertas

  // Clientes de rede e protocolo MQTT
  WiFiClientSecure espClient;  // Cliente TLS utilizado na conexão com o broker
  PubSubClient     client;     // Cliente MQTT baseado em PubSubClient

  // Buffers e estado das mensagens recebidas e alertas
  bool   novaMsg = false;       // Flag que sinaliza recebimento de nova mensagem
  char   msgAtual[64];          // Buffer da última mensagem recebida via MQTT
  char   bufferMsgAlerta[128];  // Buffer temporário para formatar alertas antes do envio
  Alerta alertas[29];           // Tabela fixa de alertas monitorados pelo sistema

  // Instância estática e controle de reconexão não bloqueante
  static MqttManager* _instance;                        // Ponteiro para o callback estático
  unsigned long       ultimoIntervaloReconexao = 0;     // Timestamp da última tentativa (ms)
  const unsigned long intervaloReconexao       = 5000;  // Intervalo entre tentativas (5 s)

  // Configura e inicia a conexão Wi-Fi de forma não bloqueante.
  void setupWifi();

  // Processa uma mensagem recebida no tópico assinado.
  void handleMsg(char* topico, byte* mensagem, unsigned int tamanho);

  // Callback estático exigido pela biblioteca PubSubClient.
  static void mqttCallback(char* topico, byte* mensagem, unsigned int tamanho);

 public:
  // Configura as credenciais Wi-Fi e os dados de conexão com o broker MQTT.
  MqttManager(const char* ssid,
              const char* wifiSenha,
              const char* servidor,
              int         porta,
              const char* usuario,
              const char* usuarioSenha);

  // Inicializa o Wi-Fi, configura o cliente MQTT e define os tópicos iniciais.
  void begin(const char* topicoComandos   = nullptr,
             const char* topicoTelemetria = nullptr,
             const char* topicoAlertas    = nullptr);

  // Tenta reconectar ao Wi-Fi e ao broker MQTT sem bloquear o loop principal.
  void reconnect();

  // Mantém a conexão MQTT ativa e retorna true quando há nova mensagem recebida.
  bool handle();

  // Publica uma mensagem em um dos tópicos configurados (TOPICO_*).
  bool publish(uint8_t topico, const char* mensagem);

  // Verifica se o cliente MQTT está conectado ao broker.
  bool isConnected();

  // Copia a última mensagem recebida para o buffer informado.
  void getMensagem(char* buffer, size_t tamanho) const { snprintf(buffer, tamanho, msgAtual); }

  // Gerenciamento do estado e envio dos alertas cadastrados.
  void ativarAlerta(int codigoAlerta);
  void desativarAlerta(int codigoAlerta);
  bool isAlertaEnviado(int codigoAlerta) { return alertas[codigoAlerta].enviado; }
  bool publicarMensagensAlerta(bool forcarReenvio = false);

  // Define ou atualiza os tópicos MQTT em tempo de execução.
  void setTopicoTelemetria(const char* topico) { mqtt_topico_telemetria = topico; }  // Tópico de telemetria
  void setTopicoComandos(const char* topico) { mqtt_topico_comandos = topico; }      // Tópico de comandos
  void setTopicoAlertas(const char* topico) { mqtt_topico_alertas = topico; }        // Tópico de alertas
};

#endif
