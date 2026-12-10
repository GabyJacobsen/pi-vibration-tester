#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "web_page.h"
#include "vibration_buffers.h"

// =====================================================================================
// MÓDULO DE REDE, CAPTIVE PORTAL, API REST E NUVEM (CORE 0 DA ESP32)
// Equipe Ad Astra • IFSC Câmpus Florianópolis
// =====================================================================================

#define AP_SSID       "Bancada-OBSAT"
#define AP_PASS       "12345678"
#define DNS_PORT      53

// Referências para variáveis e funções do controlador principal (Core 1)
extern volatile float freqMedidaHz;
extern volatile float setpointDinamicoHz;
extern volatile float curGX;
extern volatile float curGY;
extern volatile float acelPicoG;
extern volatile int   pulsoAtualPWM;
extern volatile int   remainingTimeSec;
extern volatile int   targetFreq;
extern volatile int   targetTimeSec;
extern volatile bool  joystickHabilitado;
extern volatile bool  watchdogSensorHabilitado;
extern volatile bool  sensorWatchdogFalha;
extern VibrationDataRecorder dataRecorder;

extern bool estaExecutandoEnsaio();
extern const char* obterEstadoFsmString();
extern const char* obterModoAtivoString();

// Comandos thread-safe (Core 0 -> Mailbox -> Core 1): nunca acessam ESC/FSM direto do Core 0
extern void solicitarInicioViaWeb(const String &modo, int freq, int duracao);
extern void solicitarEstopViaWeb();
extern void solicitarResetViaWeb();

static WebServer webServer(80);
static DNSServer dnsServer;
static Preferences nvsPrefs;
static String savedWebhookUrl = "";

static void handleCaptiveRedirect() {
  webServer.sendHeader("Location", "http://192.168.4.1/", true);
  webServer.send(302, "text/plain", "");
}

static void configurarRotasWeb() {
  // Página Principal SPA
  webServer.on("/", HTTP_GET, []() {
    webServer.send_P(200, "text/html", INDEX_HTML);
  });

  // Rotas de Sonda de Captive Portal (Android, iOS, macOS, Windows)
  webServer.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/gen_204", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/library/test/success.html", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
  webServer.on("/redirect", HTTP_GET, handleCaptiveRedirect);

  // Telemetria em Tempo Real (Polling leve a 350 ms)
  webServer.on("/api/telemetria", HTTP_GET, []() {
    bool running = estaExecutandoEnsaio();
    String staIpStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "Desconectado";

    char json[440];
    snprintf(json, sizeof(json),
      "{\"freq\":%.1f,\"setpoint\":%.1f,\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,"
      "\"pwm\":%d,\"remaining\":%d,\"targetTime\":%d,\"targetFreq\":%d,"
      "\"mode\":\"%s\",\"running\":%s,\"stateStr\":\"%s\",\"heap\":%u,\"staIp\":\"%s\","
      "\"joyEnabled\":%s,\"wdEnabled\":%s,\"wdFault\":%s}",
      freqMedidaHz,
      setpointDinamicoHz,
      curGX,
      curGY,
      acelPicoG,
      pulsoAtualPWM,
      remainingTimeSec,
      targetTimeSec,
      targetFreq,
      obterModoAtivoString(),
      running ? "true" : "false",
      obterEstadoFsmString(),
      ESP.getFreeHeap(),
      staIpStr.c_str(),
      joystickHabilitado ? "true" : "false",
      watchdogSensorHabilitado ? "true" : "false",
      sensorWatchdogFalha ? "true" : "false"
    );
    webServer.send(200, "application/json", json);
  });

  // Rearme da Bancada / Sair de Parada de Emergência (E-STOP -> PRONTA)
  webServer.on("/api/reset", HTTP_GET, []() {
    solicitarResetViaWeb();
    webServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Bancada rearmada e pronta para operacao.\"}");
  });

  // Configuração em tempo real do Joystick Físico e do Watchdog do Sensor
  webServer.on("/api/hw-config", HTTP_GET, []() {
    if (webServer.hasArg("joy")) {
      joystickHabilitado = (webServer.arg("joy").toInt() != 0);
    }
    if (webServer.hasArg("wd")) {
      watchdogSensorHabilitado = (webServer.arg("wd").toInt() != 0);
    }
    char resp[140];
    snprintf(resp, sizeof(resp),
      "{\"status\":\"ok\",\"joyEnabled\":%s,\"wdEnabled\":%s}",
      joystickHabilitado ? "true" : "false",
      watchdogSensorHabilitado ? "true" : "false"
    );
    webServer.send(200, "application/json", resp);
  });

  // Disparo de Ensaio Remoto (via mailbox segura para o Core 1)
  webServer.on("/api/start", HTTP_GET, []() {
    if (!webServer.hasArg("mode")) {
      webServer.send(400, "application/json", "{\"error\":\"Parametro mode ausente\"}");
      return;
    }
    String m = webServer.arg("mode");
    int f = webServer.hasArg("freq") ? webServer.arg("freq").toInt() : 230;
    int t = webServer.hasArg("time") ? webServer.arg("time").toInt() : 60;

    solicitarInicioViaWeb(m, f, t);
    webServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Ensaio iniciado via Web\"}");
  });

  // Parada de Emergência (E-STOP)
  webServer.on("/api/estop", HTTP_GET, []() {
    solicitarEstopViaWeb();
    webServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"E-STOP acionado (1000 us)\"}");
  });

  // Pacote Pós-Ensaio (Série Temporal + 1024 amostras a 1 kHz para FFT no navegador)
  webServer.on("/api/ensaio-dados", HTTP_GET, []() {
    dataRecorder.enviarJsonPosEnsaio(webServer);
  });

  // Escaneamento de Redes Wi-Fi Locais (apenas permitido fora do ensaio)
  webServer.on("/api/wifi/scan", HTTP_GET, []() {
    if (estaExecutandoEnsaio()) {
      webServer.send(409, "application/json", "{\"status\":\"busy\",\"networks\":[]}");
      return;
    }
    int n = WiFi.scanNetworks();
    String json = "{\"status\":\"ok\",\"networks\":[";
    for (int i = 0; i < n; i++) {
      if (i > 0) json += ",";
      json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
    }
    json += "]}";
    WiFi.scanDelete();
    webServer.send(200, "application/json", json);
  });

  // Conexão da ESP32 a uma Rede Wi-Fi Externa + Persistência NVS
  webServer.on("/api/wifi/connect", HTTP_POST, []() {
    if (estaExecutandoEnsaio()) {
      webServer.send(409, "application/json", "{\"status\":\"busy\",\"msg\":\"Aguarde o fim do ensaio\"}");
      return;
    }
    String body = webServer.arg("plain");
    // Extração simples dos campos JSON (sem exigir biblioteca ArduinoJson extra)
    auto extractField = [&body](const String &key) -> String {
      String token = "\"" + key + "\"";
      int p = body.indexOf(token);
      if (p < 0) return "";
      int colon = body.indexOf(':', p + token.length());
      if (colon < 0) return "";
      int q1 = body.indexOf('"', colon + 1);
      if (q1 < 0) return "";
      int q2 = body.indexOf('"', q1 + 1);
      if (q2 < 0) return "";
      return body.substring(q1 + 1, q2);
    };

    String ssid = extractField("ssid");
    String pass = extractField("password");
    String hook = extractField("webhookUrl");

    nvsPrefs.begin("adastra_net", false);
    if (ssid.length() > 0) nvsPrefs.putString("ssid", ssid);
    if (pass.length() > 0) nvsPrefs.putString("pass", pass);
    if (hook.length() > 0) {
      nvsPrefs.putString("hook", hook);
      savedWebhookUrl = hook;
    }
    nvsPrefs.end();

    if (ssid.length() > 0) {
      WiFi.begin(ssid.c_str(), pass.c_str());
      unsigned long t0 = millis();
      while (WiFi.status() != WL_CONNECTED && (millis() - t0 < 5500)) {
        delay(200);
      }
    }

    String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "Desconectado";
    String resp = "{\"status\":\"ok\",\"staIp\":\"" + ipStr + "\",\"msg\":\"Status STA: " + ipStr + "\"}";
    webServer.send(200, "application/json", resp);
  });

  // Sincronização HTTPS POST com Google Planilhas via ESP32 (quando conectada ao Wi-Fi STA)
  webServer.on("/api/cloud/sync", HTTP_POST, []() {
    if (WiFi.status() != WL_CONNECTED) {
      webServer.send(503, "application/json", "{\"status\":\"offline\",\"msg\":\"ESP32 sem Wi-Fi STA\"}");
      return;
    }
    String body = webServer.arg("plain");
    int rIdx = body.indexOf("\"report\":");
    String reportJson = (rIdx >= 0) ? body.substring(rIdx + 9, body.lastIndexOf('}')) : body;

    if (savedWebhookUrl.length() < 10) {
      webServer.send(400, "application/json", "{\"status\":\"error\",\"msg\":\"Webhook URL nao configurada\"}");
      return;
    }

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient https;
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (https.begin(client, savedWebhookUrl)) {
      https.addHeader("Content-Type", "application/json");
      int httpCode = https.POST(reportJson);
      https.end();
      if (httpCode >= 200 && httpCode < 400) {
        webServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Sincronizado via ESP32!\"}");
        return;
      }
    }
    webServer.send(502, "application/json", "{\"status\":\"error\",\"msg\":\"Falha HTTPS\"}");
  });

  // Qualquer URL desconhecida redireciona para a plataforma (Captive Portal Catch-All)
  webServer.onNotFound([]() {
    handleCaptiveRedirect();
  });

  webServer.begin();
}

// Tarefa FreeRTOS fixada no Core 0 (isola Wi-Fi e HTTP do laço de 1 kHz do Core 1)
static void webServerTaskCore0(void *pvParameters) {
  for (;;) {
    dnsServer.processNextRequest();
    webServer.handleClient();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

inline void iniciarServidorWebCore0() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress apIP = WiFi.softAPIP();

  Serial.print("[WI-FI AP] SSID: ");
  Serial.print(AP_SSID);
  Serial.print(" | IP: ");
  Serial.println(apIP);

  // Captive Portal DNS: resolve todos os domínios (*) para 192.168.4.1
  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(DNS_PORT, "*", apIP);

  if (MDNS.begin("bancada")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("[mDNS] Ativo em: http://bancada.local");
  }

  // Recupera credenciais Wi-Fi STA salvas anteriormente na NVS
  nvsPrefs.begin("adastra_net", true);
  String ssid = nvsPrefs.getString("ssid", "");
  String pass = nvsPrefs.getString("pass", "");
  savedWebhookUrl = nvsPrefs.getString("hook", "");
  nvsPrefs.end();

  if (ssid.length() > 0) {
    Serial.print("[WI-FI STA] Tentando reconectar a: ");
    Serial.println(ssid);
    WiFi.begin(ssid.c_str(), pass.c_str());
  }

  configurarRotasWeb();

  // Cria a tarefa do servidor web no Core 0
  xTaskCreatePinnedToCore(
    webServerTaskCore0,
    "WebTaskCore0",
    8192,
    NULL,
    1,
    NULL,
    0 // Core 0 (Protocol CPU)
  );
}

#endif
