#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <SPI.h>
#include <SD.h>

// Define os pinos para o módulo SD Card
#define SD_CS_PIN 5

// --- NOVO: ESTRUTURA PARA ARMAZENAR OS DADOS NA MEMÓRIA ---
typedef struct {
  char idTag[33];
  char dataHoraLeitura[20];
  char idDispositivo[12];
} LeituraTAG;

// --- NOVO: BUFFER PARA ARMAZENAR AS LEITURAS ---
// Define o número máximo de registros que podemos guardar na memória.
// Cuidado para não usar toda a RAM do ESP32!
const int MAX_LEITURAS_BUFFER = 50; 
LeituraTAG bufferDeLeituras[MAX_LEITURAS_BUFFER];
int leiturasNoBuffer = 0; // Contador de quantos registros estão no buffer

// Buffer para a mensagem recebida via ESP-NOW
char mensagem_recebida[250];

// Protótipos das funções
void appendFile(fs::FS &fs, const char *path, const char *message);
void processaEExibeLog(fs::FS &fs, const char *path); // Função readFile foi renomeada e modificada

// Função de callback para quando os dados são recebidos (sem alterações)
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  memcpy(mensagem_recebida, incomingData, len);
  mensagem_recebida[len] = '\0';

  if (strcmp(mensagem_recebida, "r") == 0) {
    Serial.println("\n>>> Comando de processamento recebido do remetente! <<<");
    processaEExibeLog(SD, "/log_leituras_csv.txt");
  } else {
    Serial.println("======================================");
    Serial.print("Nova Leitura (CSV) Recebida. Conteúdo: ");
    Serial.println(mensagem_recebida);
    appendFile(SD, "/log_leituras_csv.txt", mensagem_recebida);
    Serial.println("======================================");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Inicializando o ESP32 Receptor (Modo: Processamento em Buffer)...");

  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("Falha ao montar o cartão SD.");
    return;
  }
  Serial.println("Cartão SD inicializado com sucesso!");
  
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("\nPronto para receber dados via ESP-NOW.");
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'r' || command == 'R') {
      Serial.println("\n>>> Comando de processamento manual via Serial! <<<");
      processaEExibeLog(SD, "/log_leituras_csv.txt");
    }
  }
  delay(100);
}

void appendFile(fs::FS &fs, const char *path, const char *message) {
  Serial.println("Armazenando no cartão SD...");
  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("-> Falha ao abrir o arquivo para anexar");
    return;
  }
  if (!file.println(message)) {
    Serial.println("-> Erro ao anexar a mensagem");
  }
  file.close();
}

// --- FUNÇÃO PRINCIPAL MODIFICADA ---
// Lê o arquivo, quebra os dados, salva no buffer, exibe tudo e limpa o arquivo.
void processaEExibeLog(fs::FS &fs, const char *path) {
  
  File file = fs.open(path, FILE_READ);
  if (!file || file.isDirectory()) {
    Serial.println("Falha ao abrir o arquivo para leitura");
    return;
  }

  // --- PASSO 1: Exibe o conteúdo bruto do arquivo (como na imagem) ---
  Serial.printf("\n--- Lendo arquivo: %s ---\n", path);
  if (file.size() == 0) {
    Serial.println("(Arquivo está vazio)");
  } else {
    // É preciso "rebobinar" o arquivo para ler do início
    file.seek(0);
    while(file.available()){
      Serial.write(file.read());
    }
  }
  Serial.println("--- Fim da leitura bruta ---");


  // --- PASSO 2: Carregar e processar os dados do arquivo para o buffer ---
  // "Rebobina" o arquivo para ler novamente, desta vez para processar
  file.seek(0); 
  leiturasNoBuffer = 0; // Zera o contador do buffer
  
  while (file.available() && leiturasNoBuffer < MAX_LEITURAS_BUFFER) {
    String linha = file.readStringUntil('\n');
    linha.trim(); // Remove espaços ou quebras de linha extras

    if (linha.length() > 0) {
      // Converte a String do Arduino para um char array para usar com strtok
      char linha_c[250];
      strcpy(linha_c, linha.c_str());

      // Quebra a string pela vírgula
      char *token = strtok(linha_c, ",");
      if (token != NULL) {
        strcpy(bufferDeLeituras[leiturasNoBuffer].idTag, token);
      }
      
      token = strtok(NULL, ",");
      if (token != NULL) {
        strcpy(bufferDeLeituras[leiturasNoBuffer].dataHoraLeitura, token);
      }

      token = strtok(NULL, ",");
      if (token != NULL) {
        strcpy(bufferDeLeituras[leiturasNoBuffer].idDispositivo, token);
      }
      
      leiturasNoBuffer++; // Incrementa o contador de registros no buffer
    }
  }
  file.close(); // Fecha o arquivo após a leitura

  // --- PASSO 3: Exibir os dados que foram armazenados no buffer da memória ---
  Serial.printf("\n--- Exibindo %d registros armazenados no buffer da memória ---\n", leiturasNoBuffer);
  for (int i = 0; i < leiturasNoBuffer; i++) {
    Serial.printf("Registro #%d: \n", i + 1);
    Serial.printf("  ID Tag: %s\n", bufferDeLeituras[i].idTag);
    Serial.printf("  Data/Hora: %s\n", bufferDeLeituras[i].dataHoraLeitura);
    Serial.printf("  Dispositivo: %s\n\n", bufferDeLeituras[i].idDispositivo);
  }
  Serial.println("--- Fim da exibição do buffer ---");
  // A partir daqui, você poderia usar os dados em 'bufferDeLeituras' para qualquer lógica.

  // --- PASSO 4: Limpar o arquivo no SD Card ---
  Serial.println("\nLimpando o arquivo de log...");
  if(fs.remove(path)){
      Serial.println("Arquivo de log removido com sucesso.");
  } else {
      Serial.println("Não foi possível remover o arquivo de log.");
  }
  
  // Recria o arquivo vazio
  file = fs.open(path, FILE_WRITE);
  if(file){
      Serial.println("Novo arquivo de log criado. Pronto para novos registros.");
      file.close();
  } else {
      Serial.println("Não foi possível criar o novo arquivo de log.");
  }
  Serial.println("-----------------------------------------");
}