#include <Arduino.h>
#include <WiFi.h>

// Função para exibir o endereço MAC do ESP32 no Monitor Serial
void setup() {
  // Inicia a comunicação serial a 115200 bps
  Serial.begin(115200);

  // Configura o modo Wi-Fi como estação (necessário para obter o MAC)
  WiFi.mode(WIFI_STA);

  // Imprime o endereço MAC do dispositivo
  Serial.println("======================================");
  Serial.print("Endereço MAC deste ESP32: ");
  Serial.println(WiFi.macAddress());
  Serial.println("======================================");
  Serial.println("Anote este endereço para usá-lo no código do ESP32 remetente.");
}

void loop() {
  // O loop pode ficar vazio, pois a ação só é necessária no setup
}