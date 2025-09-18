#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

// Coloque aqui o endereço MAC do ESP32 RECEPTOR
uint8_t enderecoMacReceptor[] = {0xA0, 0xB7, 0x65, 0x64, 0x68, 0xC8};

// Estrutura da mensagem (deve ser a mesma no remetente e no receptor)
typedef struct struct_mensagem {
  char texto[250];
} struct_mensagem;

// Cria uma instância da estrutura de mensagem
struct_mensagem minhaMensagem;

// Objeto para informações do peer (receptor)
esp_now_peer_info_t infoPeer;

// Função de callback chamada quando uma mensagem é enviada
void aoEnviar(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\nStatus do último envio: ");
  if (status == ESP_NOW_SEND_SUCCESS) {
    Serial.println("Mensagem entregue com sucesso!");
  } else {
    Serial.println("Falha na entrega da mensagem.");
  }
}

void setup() {
  // Inicia a comunicação serial a 115200 bps
  Serial.begin(115200);
  Serial.println("ESP32 Remetente inicializado.");

  // Configura o dispositivo como uma estação Wi-Fi
  WiFi.mode(WIFI_STA);

  // Inicializa o ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESP-NOW");
    return;
  }

  // Registra a função de callback de envio
  esp_now_register_send_cb(aoEnviar);

  // Configura as informações do peer (receptor)
  memcpy(infoPeer.peer_addr, enderecoMacReceptor, 6);
  infoPeer.channel = 0;
  infoPeer.encrypt = false;

  // Adiciona o peer
  if (esp_now_add_peer(&infoPeer) != ESP_OK) {
    Serial.println("Falha ao adicionar o peer");
    return;
  }
}

void loop() {
  // Monta a mensagem a ser enviada
  static int contador = 0;
  snprintf(minhaMensagem.texto, sizeof(minhaMensagem.texto), "Olá do Remetente! Mensagem número: %d", contador++);

  // Envia a mensagem via ESP-NOW
  esp_err_t resultado = esp_now_send(enderecoMacReceptor, (uint8_t *) &minhaMensagem, sizeof(minhaMensagem));

  // Imprime a mensagem enviada no Monitor Serial
  Serial.print("Mensagem enviada: '");
  Serial.print(minhaMensagem.texto);
  Serial.print("'");

  // Aguarda 5 segundos antes de enviar a próxima mensagem
  delay(5000);
}