  #include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>

const char* ssid = "iPhone de Gabriel";
const char* password = "Gabriel12";
const char* servidor = "https://smart-parking-api-qbvl.onrender.com/api/vagas";
WiFiClientSecure cliente;
HTTPClient http;
char linha[80];
size_t pos = 0;
bool descarte = false;
String atual, enviado;
bool pendente = false;
bool sessao = false;
unsigned long ultimaTentativa = 0;
unsigned long espera = 0;

void receber() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      linha[pos] = 0;
      if (!descarte && pos == 21 && strncmp(linha, "VAGAS:", 6) == 0) {
        bool valido = true;
        String json = "{\"vagas\":[";
        for (int i = 0; i < 8; i++) {
          char v = linha[6 + 2*i];
          if ((v != '0' && v != '1') || (i < 7 && linha[7+2*i] != ',')) { valido = false; break; }
          if (i) json += ',';
          json += (v == '1' ? "true" : "false");
        }
        if (valido) {
          json += "]}";
          if (json != atual) { atual = json; pendente = true; espera = 0; }
        }
      }
      pos = 0; descarte = false;
    } else if (!descarte) {
      if (pos < sizeof(linha)-1) linha[pos++] = c;
      else descarte = true;
    }
  }
}

void setup() {
  Serial.begin(9600);
  Serial.setDebugOutput(false);
  Serial.setRxBufferSize(512);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  cliente.setInsecure(); // Mantem a configuracao anterior; sem validacao TLS.
  Serial.println("ESP8266 iniciado. Conectando ao Wi-Fi...");
}

void loop() {
  receber();
  if (WiFi.status() != WL_CONNECTED) {
    if (sessao) { http.end(); cliente.stop(); sessao = false; }
    if (atual.length()) pendente = true;
    yield(); return;
  }
  static bool avisou = false;
  if (!avisou) { Serial.print("Wi-Fi conectado. IP: "); Serial.println(WiFi.localIP()); avisou = true; }
  if (pendente && millis() - ultimaTentativa >= espera) {
    unsigned long inicio = millis();
    if (!sessao) {
      sessao = http.begin(cliente, servidor);
      http.setReuse(true);
      http.setTimeout(5000);
    }
    int resposta = -1;
    if (sessao) {
      http.addHeader("Content-Type", "application/json");
      resposta = http.POST(atual);
      if (resposta > 0) http.getString(); // Consome resposta para permitir reutilizacao.
    }
    Serial.printf("HTTP: %d | Tempo: %lu ms\n", resposta, millis()-inicio);
    if (resposta >= 200 && resposta < 300) {
      enviado = atual; pendente = false; espera = 0;
    } else {
      http.end(); cliente.stop(); sessao = false; espera = 2000;
    }
    ultimaTentativa = millis();
  }
  yield();
}
