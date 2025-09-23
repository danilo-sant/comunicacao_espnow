#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>

// =========================================================================
// ATENÇÃO: Coloque aqui o endereço MAC do seu ESP32 RECEPTOR
// =========================================================================
uint8_t enderecoMacReceptor[] = {0xA0, 0xB7, 0x65, 0x64, 0x68, 0xC8};

// Estrutura foi removida. Usaremos um buffer de caracteres (string).
char mensagem_para_enviar[250];

// Objeto para informações do peer (receptor)
esp_now_peer_info_t infoPeer;

// Função de callback chamada quando uma mensagem é enviada
void aoEnviar(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Status do último envio: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Sucesso" : "Falha");
}

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Remetente inicializado (Modo: String CSV).");
  randomSeed(micros());
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESP-NOW");
    return;
  }

  esp_now_register_send_cb(aoEnviar);
  memcpy(infoPeer.peer_addr, enderecoMacReceptor, 6);
  infoPeer.channel = 0;
  infoPeer.encrypt = false;

  if (esp_now_add_peer(&infoPeer) != ESP_OK) {
    Serial.println("Falha ao adicionar o peer");
    return;
  }
}

// Função para gerar uma ID de tag aleatória em formato hexadecimal
void gerarIdTagAleatoria(char* buffer, size_t tamanho) {
  for (size_t i = 0; i < tamanho - 1; ++i) {
    int randomNum = random(0, 16);
    buffer[i] = "0123456789abcdef"[randomNum];
  }
  buffer[tamanho - 1] = '\0';
}

void loop() {
  static int contador_envios = 0;

  if (contador_envios < 10) {
    // --- MODO DE ENVIO DE DADOS ---
    char idTag[33];
    char dataHoraLeitura[20];
    const char* idDispositivo = "ESP32_001";

    gerarIdTagAleatoria(idTag, sizeof(idTag));
    snprintf(dataHoraLeitura, sizeof(dataHoraLeitura), "2025-09-23T%02d:%02d:%02d", 
             random(0,24), random(0,60), random(0,60));
    
    // Monta a string final no formato CSV
    snprintf(mensagem_para_enviar, sizeof(mensagem_para_enviar), "%s,%s,%s",
             idTag, dataHoraLeitura, idDispositivo);
             
    Serial.printf("Enviando dado #%d: %s\n", contador_envios + 1, mensagem_para_enviar);
    contador_envios++;

  } else {
    // --- MODO DE ENVIO DE COMANDO ---
    // Prepara a string de comando 'r'
    strcpy(mensagem_para_enviar, "r");
    
    Serial.println("\nEnviando comando 'r' para leitura e limpeza do log no receptor...\n");
    
    // Zera o contador para o próximo ciclo
    contador_envios = 0;
  }

  // Envia a string (seja com dados CSV ou com o comando 'r')
  esp_now_send(enderecoMacReceptor, (uint8_t *) mensagem_para_enviar, strlen(mensagem_para_enviar) + 1);

  // Aguarda 5 segundos entre os envios
  delay(5000); 
}