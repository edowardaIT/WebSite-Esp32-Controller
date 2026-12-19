/*
  WebServerLed
  Servidor web no ESP32 para ligar e desligar LEDs pelo navegador.

  Como usar:
  1. Copie "secrets.example.h" para "secrets.h" e preencha com os dados da sua rede.
  2. Grave o sketch na placa e abra o Monitor Serial (115200 baud).
  3. Acesse no navegador o IP mostrado no monitor (ex.: http://192.168.0.104).
*/

#include <WiFi.h>
#include <WebServer.h>

#include "secrets.h"  // define WIFI_SSID e WIFI_PASSWORD (este arquivo NÃO vai para o Git)

// ---------------------------------------------------------------
// 1) CONFIGURAÇÃO E DADOS
// ---------------------------------------------------------------
constexpr uint16_t PORTA_HTTP = 80;
constexpr uint32_t TEMPO_LIMITE_WIFI_MS = 20000;  // desiste de conectar após 20 s

// Cada LED é descrito por um "registro": nome na página, pino e estado atual.
struct Led {
  const char* nome;
  uint8_t pino;
  bool ligado;
};

// Para adicionar um LED, basta incluir uma linha nesta tabela.
Led leds[] = {
  {"GPIO 26", 26, false},
  {"GPIO 25", 25, false},
};
constexpr size_t QUANTIDADE_LEDS = sizeof(leds) / sizeof(leds[0]);

WebServer server(PORTA_HTTP);

// ---------------------------------------------------------------
// 2) PÁGINA HTML
// ---------------------------------------------------------------

// Parte fixa da página. O "raw string" dispensa o uso de \" dentro do HTML.
const char PAGINA_CABECALHO[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="icon" href="data:,">
  <title>Servidor Web ESP32</title>
  <style>
    body   { font-family: Helvetica, Arial, sans-serif; text-align: center; }
    .botao { background-color: #4CAF50; border: none; color: white;
             padding: 16px 40px; font-size: 30px; margin: 2px; cursor: pointer; }
    .botao.desligar { background-color: #555555; }
  </style>
</head>
<body>
  <h1>Servidor Web ESP32</h1>
)rawliteral";

const char PAGINA_RODAPE[] = "</body></html>";

// Parte variável: o trecho de HTML de UM LED, conforme o estado dele.
String montarBlocoDoLed(const Led& led) {
  const char* estado = led.ligado ? "ligado" : "desligado";
  const char* acao = led.ligado ? "off" : "on";
  const char* textoBotao = led.ligado ? "DESLIGAR" : "LIGAR";
  const char* classeBotao = led.ligado ? "botao desligar" : "botao";

  String bloco;
  bloco += "<p>" + String(led.nome) + " - Estado: " + estado + "</p>";
  bloco += "<p><a href=\"/" + String(led.pino) + "/" + acao + "\">";
  bloco += "<button class=\"" + String(classeBotao) + "\">" + textoBotao + "</button></a></p>";
  return bloco;
}

// ---------------------------------------------------------------
// 3) TRATAMENTO DAS REQUISIÇÕES
// ---------------------------------------------------------------
void tratarPaginaInicial() {
  String html;
  html.reserve(1500);  // reserva memória de uma vez, em vez de realocar várias vezes
  html += PAGINA_CABECALHO;
  for (const Led& led : leds) {
    html += montarBlocoDoLed(led);
  }
  html += PAGINA_RODAPE;
  server.send(200, "text/html; charset=utf-8", html);
}

// Responde "303 See Other": manda o navegador voltar para a página inicial.
void redirecionarParaInicio() {
  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");
}

// Uma única função para ligar OU desligar QUALQUER LED da tabela.
void alterarLed(size_t indice, bool ligar) {
  Led& led = leds[indice];
  led.ligado = ligar;
  digitalWrite(led.pino, ligar ? HIGH : LOW);
  Serial.printf("%s -> %s\n", led.nome, ligar ? "ligado" : "desligado");
  redirecionarParaInicio();
}

void registrarRotas() {
  server.on("/", tratarPaginaInicial);

  // Cria as rotas /<pino>/on e /<pino>/off para cada LED da tabela.
  for (size_t i = 0; i < QUANTIDADE_LEDS; i++) {
    const String base = "/" + String(leds[i].pino);
    server.on(base + "/on", [i]() { alterarLed(i, true); });
    server.on(base + "/off", [i]() { alterarLed(i, false); });
  }

  server.onNotFound([]() {
    server.send(404, "text/plain", "Pagina nao encontrada");
  });
}

// ---------------------------------------------------------------
// 4) WI-FI
// ---------------------------------------------------------------
bool conectarWifi() {
  Serial.printf("Conectando a %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const uint32_t inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - inicio > TEMPO_LIMITE_WIFI_MS) {
      Serial.println("\nFalha: tempo limite esgotado.");
      return false;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.printf("\nWi-Fi conectado. IP: %s\n", WiFi.localIP().toString().c_str());
  return true;
}

// ---------------------------------------------------------------
// 5) PROGRAMA PRINCIPAL
// ---------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  for (const Led& led : leds) {
    pinMode(led.pino, OUTPUT);
    digitalWrite(led.pino, LOW);
  }

  if (!conectarWifi()) {
    Serial.println("Reiniciando em 5 segundos...");
    delay(5000);
    ESP.restart();
  }

  registrarRotas();
  server.begin();
  Serial.println("Servidor HTTP iniciado.");
}

void loop() {
  server.handleClient();
}
