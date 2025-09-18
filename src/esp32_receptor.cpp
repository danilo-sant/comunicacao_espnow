// receptor.cpp - CORRIGIDO

#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <SPI.h>
#include <SD.h>

// Define os pinos para o módulo SD Card
#define SD_CS_PIN 5

// **PASSO 1: Adicionar a mesma estrutura de dados do remetente**
// Isso garante que ambos os ESPs "falem a mesma língua".
typedef struct struct_mensagem {
  char texto[250];
} struct_mensagem;

// Cria uma instância da estrutura para receber a mensagem
struct_mensagem minhaMensagem;

// Protótipos das funções
void appendFile(fs::FS &fs, const char *path, const char *message);

// **PASSO 2: Modificar a função de callback para usar a struct**
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  // Copia os dados recebidos diretamente para a estrutura
  memcpy(&minhaMensagem, incomingData, sizeof(minhaMensagem));

  Serial.print("Mensagem recebida de: ");
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", mac[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.println();
  
  // Acessa o texto através do membro da struct
  Serial.print("Conteúdo: ");
  Serial.println(minhaMensagem.texto);
  Serial.println("Armazenando no cartão SD...");

  // Adiciona a mensagem recebida ao arquivo de log no cartão SD
  String logMessage = String("Recebido: ") + minhaMensagem.texto + "\n";
  appendFile(SD, "/log_espnow.txt", logMessage.c_str());
}

void setup() {
  Serial.begin(115200);
  Serial.println("Inicializando o ESP32 Receptor...");

  // Inicializa o módulo SD Card
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("Falha ao montar o cartão SD. Verifique as conexões ou o formato do cartão.");
    return; // Se o SD é essencial, podemos parar a execução aqui.
  } else {
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
      Serial.println("Nenhum cartão SD encontrado.");
    } else {
      Serial.println("Cartão SD inicializado com sucesso!");
    }
  }

  // Coloca o dispositivo no modo Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Inicializa o ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESP-NOW");
    return;
  }

  // Registra a função de callback para recebimento de dados
  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("Pronto para receber dados via ESP-NOW.");
}

void loop() {
  // O loop pode ficar vazio, pois o recebimento é gerenciado por interrupções (callback)
  delay(1000);
}

// Função para anexar dados a um arquivo no cartão SD (sem alterações)
void appendFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Anexando ao arquivo: %s\n", path);

  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Falha ao abrir o arquivo para anexar");
    return;
  }
  if (file.print(message)) {
    Serial.println("Mensagem anexada com sucesso");
  } else {
    Serial.println("Erro ao anexar a mensagem");
  }
  file.close();
}