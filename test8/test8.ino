#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <WiFiManager.h>
#include <ESP8266mDNS.h>

// const char* ssid = "SSID";
// const char* password = "Senha";

const int ledPin  = D4;

ESP8266WebServer server(80);

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -3 * 3600, 60000); // corrige o fuso horário!

int chosenHour = -1;
int chosenMinute = -1;
unsigned long ledTempo = 0; // variável que conta quanto tempo o led está ligado

void setup() {


  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);


  WiFiManager wifiManager;
  wifiManager.autoConnect("AutoConnectAP");

  // WiFi.begin(ssid, password);
  // while (WiFi.status() != WL_CONNECTED) {
  //   delay(1000);
  //   Serial.println("Conectando à rede Wi-Fi...");
  // }

  Serial.println("Conectado à rede Wi-Fi");
  Serial.println("Endereço IP: ");
  Serial.println(WiFi.localIP());
  

  //DEFININDO UM DNS PARA O IP SELECIONADO


  // Set up mDNS responder:
  // - O PRIMEIRO ARGUMENTO É O NOME DO DOMINÍO, ABAIXO O NOME DO DOMINIO
  //   É "teste.local"
  // - O SEGUNDO ARGUMENTO É O ENDEREÇO DE IP A SER ANUNCIADO
  //   ENVIAMOS O ENDEREÇO DE IP NA REDE WI-FI
    if (!MDNS.begin("teste")) {
    Serial.println("Error setting up MDNS responder!");
    while (1) { delay(1000); }
  }
  Serial.println("mDNS responder started");

  // INICIA TCP (HTTP) server
  server.begin();
  Serial.println("TCP server started");

  // ADICIONA SERVIÇO PARA MDNS-SD
  MDNS.addService("http", "tcp", 80);


////////////////////////////////////////////////////


  timeClient.begin();

  server.on("/", handleRoot);
  server.on("/set-time", handleSetTime);
  server.begin();
  Serial.println("Servidor web iniciado");
  }

void loop() {
  server.handleClient();
  timeClient.update();

  // verifica se o horário atual é igual ao horário escolhido
  int currentHour = timeClient.getHours();
  int currentMinute = timeClient.getMinutes();
  int currentSecond = timeClient.getSeconds();

  if (currentHour == chosenHour && currentMinute == chosenMinute && currentSecond == 0) {
    digitalWrite(ledPin, HIGH); // Liga o LED
    ledTempo = millis(); // começa a contar quanto tempo o led está ligado
  }

  // depois de 10 segundos, o led é desligado
  if (millis() - ledTempo >= 10000) {
    digitalWrite(ledPin, LOW);
  }
}

void handleRoot() {

  // página inicial
  
  String_html = "<html><head><meta charset='UTF-8'><style>"
                "body { font-family: Arial, sans-serif; background-color: #f0f0f0; color: #333; display: flex; justify-content: center; align-items: center; height: 100vh; margin: 0; }"
                "h1 { color: #444; }"
                "form { background-color: #fff; padding: 20px; border-radius: 10px; box-shadow: 0 0 10px rgba(0,0,0,0.1); }"
                "input[type='number'] { width: 100%; padding: 10px; margin: 10px 0; border: 1px solid #ccc; border-radius: 5px; }"
                "input[type='submit'] { background-color: #4CAF50; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; }"
                "input[type='submit']:hover { background-color: #45a049; }"
                "</style></head><body>"
                "<form action='/set-time' method='GET'>"
                "<h1>Defina o horário desejado!</h1>"
                "Hora: <input type='number' name='hour' min='0' max='23' required><br>"
                "Minuto: <input type='number' name='minute' min='0' max='59' required><br>"
                "<input type='submit' value='Definir'>"
                "</form>"
                "</body></html>";
  server.send(200, "text/html", html);
}

void handleSetTime() {
  if (server.hasArg("hour") && server.hasArg("minute")) {
    chosenHour = server.arg("hour").toInt();
    chosenMinute = server.arg("minute").toInt();
    Serial.printf("Horário definido: %02d:%02d\n", chosenHour, chosenMinute);

    // estilização da segunda tela de horário definido com sucesso (popup)
    
    String_html = "<!DOCTYPE html><html lang='pt-br'><head>"
                  "<meta charset='UTF-8'>"
                  "<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
                  "<title>Horário Definido</title>"
                  "<style>"
                  "body { font-family: Arial, sans-serif; background-color: #f0f0f0; color: #333; text-align: center; padding: 50px; }"
                  "h1 { color: #4CAF50; }"
                  "</style></head><body>"
                  "<h1>Horário definido com sucesso!</h1>"
                  "<p>O LED será ligado às " + String(chosenHour) + ":" + String(chosenMinute) + ".</p>"
                  "<a href='/' style='display: inline-block; margin-top: 20px; padding: 10px 20px; background-color: #4CAF50; color: white; text-decoration: none; border-radius: 5px;'>Voltar</a>"
                  "</body></html>";
    server.send(200, "text/html", html);
  } else {
    server.send(400, "text/plain", "Argumentos inválidos");
  }
}