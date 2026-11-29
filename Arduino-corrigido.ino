// Arduino - leitura de 8 sensores do Smart Parking
// Mantem a mesma logica do projeto original:
// HIGH = vaga livre; LOW = vaga ocupada.

const int sensores[8] = {5, 6, 7, 8, 9, 10, 11, 12};
const unsigned long INTERVALO_LEITURA = 50;
const unsigned long TEMPO_ESTABILIDADE = 250;

bool estadoEstavel[8];
bool leituraCandidata[8];
unsigned long instanteMudanca[8];
unsigned long ultimaLeitura = 0;
bool primeiraMensagem = true;

void enviarEstados() {
  Serial.print("VAGAS:");
  for (int i = 0; i < 8; i++) {
    Serial.print(estadoEstavel[i] ? 1 : 0); // 1 = ocupada; 0 = livre
    if (i < 7) Serial.print(',');
  }
  Serial.println();
}

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < 8; i++) {
    pinMode(sensores[i], INPUT);

    // Inicializa os estados com a leitura atual para evitar falsas mudancas.
    bool ocupado = (digitalRead(sensores[i]) == LOW);
    estadoEstavel[i] = ocupado;
    leituraCandidata[i] = ocupado;
    instanteMudanca[i] = millis();
  }
}

void loop() {
  unsigned long agora = millis();
  if (agora - ultimaLeitura < INTERVALO_LEITURA) return;
  ultimaLeitura = agora;

  bool houveMudanca = false;

  for (int i = 0; i < 8; i++) {
    bool leituraAtual = (digitalRead(sensores[i]) == LOW);

    if (leituraAtual != leituraCandidata[i]) {
      leituraCandidata[i] = leituraAtual;
      instanteMudanca[i] = agora;
    }

    // So confirma a mudanca se o sinal permanecer estavel por 250 ms.
    if (leituraCandidata[i] != estadoEstavel[i] &&
        agora - instanteMudanca[i] >= TEMPO_ESTABILIDADE) {
      estadoEstavel[i] = leituraCandidata[i];
      houveMudanca = true;
    }
  }

  if (primeiraMensagem || houveMudanca) {
    enviarEstados();
    primeiraMensagem = false;
  }
}
