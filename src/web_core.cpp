#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include "tesser_web.h"

AsyncWebServer server(80);

// Credenciais do WiFi (ALTERE PARA O SEU OU USE MODO AP)
const char* ssid = "Tesser_Robot";
const char* password = "tesser_control";

void tesser_web_init() {
    // 1. Inicia Filesystem
    if(!LittleFS.begin()){
        Serial.println("[FS] Erro ao montar LittleFS");
        return;
    }

    // 2. Inicia WiFi (Modo Access Point para facilitar)
    // O robô cria sua própria rede. Conecte nele!
    WiFi.softAP(ssid, password);
    Serial.print("[WIFI] AP Iniciado. IP: ");
    Serial.println(WiFi.softAPIP());

    // 3. Rota da IDE (Carrega o index.html)
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/index.html", "text/html");
    });

    // 4. Rota de Upload de Script (API)
    server.on("/api/upload", HTTP_POST, 
        [](AsyncWebServerRequest *request){
            request->send(200, "text/plain", "OK");
        },
        [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final){
            // Recebe os bytes e manda pro Kernel
            load_new_script(data, len);
        }
    );

    // 5. Inicia Servidor
    server.begin();
    Serial.println("[WEB] Tesser Studio Online.");
}
