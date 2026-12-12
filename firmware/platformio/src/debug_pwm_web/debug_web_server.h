#ifndef DEBUG_WEB_SERVER_H
#define DEBUG_WEB_SERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "debug_buffer.h"
#include "debug_web_page.h"

// =====================================================================================
// SERVIDOR WEB DO MODO DEBUG (CORE 0 DA ESP32) - WI-FI AP+STA, CAPTIVE PORTAL E API
// Equipe Ad Astra • IFSC Câmpus Florianópolis
// =====================================================================================

#define DEBUG_AP_SSID   "Bancada-OBSAT"
#define DEBUG_AP_PASS   "12345678"
#define DEBUG_DNS_PORT  53

// Variáveis e funções compartilhadas com o Core 1 (debug_pwm_web.cpp)
extern volatile int   pulsoAtualPWM;
extern volatile int   maxPulsePermitido;
extern volatile bool  estopAtivo;
extern volatile float freqMedidaHz;
extern volatile float curGX;
extern volatile float curGY;
extern volatile float acelPicoG;
extern volatile bool  adxlConectado;
extern volatile float histereseG;
extern volatile int   janelaMedicaoMs;
extern DebugTestRecorder debugRecorder;

extern void solicitarPwmViaWeb(int novoPwm);
extern void solicitarEstopViaWeb();
extern void configurarLimitePwmViaWeb(bool destravar2000);
extern void configurarSensorViaWeb(float novaHisterese, int novaJanelaMs);
extern void solicitarIniciarTesteViaWeb();
extern void solicitarFinalizarTesteViaWeb();
extern void solicitarLimparTesteViaWeb();
extern void solicitarMarcarPontoViaWeb();

static WebServer debugServer(80);
static DNSServer debugDns;
static Preferences debugPrefs;

static void handleDebugCaptiveRedirect() {
  debugServer.sendHeader("Location", "http://192.168.4.1/debug", true);
  debugServer.send(302, "text/plain", "");
}

static void configurarRotasDebugWeb() {
  // Página principal e rota dedicada /debug
  debugServer.on("/", HTTP_GET, []() {
    debugServer.send_P(200, "text/html", DEBUG_INDEX_HTML);
  });
  debugServer.on("/debug", HTTP_GET, []() {
    debugServer.send_P(200, "text/html", DEBUG_INDEX_HTML);
  });

  // Sondas de Captive Portal (Android, iOS, macOS, Windows)
  debugServer.on("/generate_204", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/gen_204", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/hotspot-detect.html", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/library/test/success.html", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/connecttest.txt", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/ncsi.txt", HTTP_GET, handleDebugCaptiveRedirect);
  debugServer.on("/redirect", HTTP_GET, handleDebugCaptiveRedirect);

  // Telemetria em tempo real (polling leve ~250 ms)
  debugServer.on("/api/debug/telemetria", HTTP_GET, []() {
    int pwm = pulsoAtualPWM;
    float pct = (pwm - 1000) / 10.0f;
    String staIpStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "Desconectado";

    char json[460];
    snprintf(json, sizeof(json),
      "{\"pwm\":%d,\"pwmPct\":%.1f,\"maxPwm\":%d,\"freq\":%.1f,"
      "\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,\"adxlOk\":%s,\"estop\":%s,"
      "\"recording\":%s,\"hasFinished\":%s,\"samples\":%u,\"duration\":%.1f,"
      "\"histG\":%.2f,\"winMs\":%d,\"heap\":%u,\"staIp\":\"%s\"}",
      pwm,
      pct,
      maxPulsePermitido,
      freqMedidaHz,
      curGX,
      curGY,
      acelPicoG,
      adxlConectado ? "true" : "false",
      estopAtivo ? "true" : "false",
      debugRecorder.recording ? "true" : "false",
      debugRecorder.hasFinishedTest ? "true" : "false",
      debugRecorder.count,
      debugRecorder.obterTempoDecorridoSeg(),
      histereseG,
      janelaMedicaoMs,
      ESP.getFreeHeap(),
      staIpStr.c_str()
    );
    debugServer.send(200, "application/json", json);
  });

  // Comando direto de PWM em malha aberta (?val=1250 ou ?delta=25 ou ?pct=25)
  debugServer.on("/api/debug/pwm", HTTP_GET, []() {
    int alvo = pulsoAtualPWM;
    if (debugServer.hasArg("val")) {
      alvo = debugServer.arg("val").toInt();
    } else if (debugServer.hasArg("delta")) {
      alvo = pulsoAtualPWM + debugServer.arg("delta").toInt();
    } else if (debugServer.hasArg("pct")) {
      float pct = constrain(debugServer.arg("pct").toFloat(), 0.0f, 100.0f);
      alvo = (int)(1000.0f + pct * 10.0f + 0.5f);
    } else {
      debugServer.send(400, "application/json", "{\"error\":\"Informe val, delta ou pct\"}");
      return;
    }

    alvo = constrain(alvo, 1000, maxPulsePermitido);
    solicitarPwmViaWeb(alvo);

    char resp[120];
    snprintf(resp, sizeof(resp), "{\"status\":\"ok\",\"pwm\":%d,\"pwmPct\":%.1f}",
             alvo, (alvo - 1000) / 10.0f);
    debugServer.send(200, "application/json", resp);
  });

  // Parada de Emergência (corta PWM imediatamente para 1000 us)
  debugServer.on("/api/debug/estop", HTTP_GET, []() {
    solicitarEstopViaWeb();
    debugServer.send(200, "application/json", "{\"status\":\"ok\",\"pwm\":1000,\"msg\":\"E-STOP acionado (1000 us)\"}");
  });

  // Configurações opcionais (teto PWM 1750/2000 us, histerese e janela do ADXL345)
  debugServer.on("/api/debug/config", HTTP_GET, []() {
    if (debugServer.hasArg("max2000")) {
      configurarLimitePwmViaWeb(debugServer.arg("max2000").toInt() != 0);
    }
    if (debugServer.hasArg("hist") || debugServer.hasArg("win")) {
      float h = debugServer.hasArg("hist") ? debugServer.arg("hist").toFloat() : histereseG;
      int w = debugServer.hasArg("win") ? debugServer.arg("win").toInt() : janelaMedicaoMs;
      configurarSensorViaWeb(h, w);
    }
    char resp[140];
    snprintf(resp, sizeof(resp), "{\"status\":\"ok\",\"maxPwm\":%d,\"histG\":%.2f,\"winMs\":%d}",
             maxPulsePermitido, histereseG, janelaMedicaoMs);
    debugServer.send(200, "application/json", resp);
  });

  // Controle de gravação do teste (Iniciar / Marcar Ponto / Finalizar / Limpar)
  debugServer.on("/api/debug/start", HTTP_GET, []() {
    solicitarIniciarTesteViaWeb();
    debugServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Gravacao do teste iniciada\"}");
  });

  debugServer.on("/api/debug/mark", HTTP_GET, []() {
    solicitarMarcarPontoViaWeb();
    debugServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Ponto marcado\"}");
  });

  debugServer.on("/api/debug/stop", HTTP_GET, []() {
    solicitarFinalizarTesteViaWeb();
    debugServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Teste finalizado e motor parado (1000 us)\"}");
  });

  debugServer.on("/api/debug/clear", HTTP_GET, []() {
    solicitarLimparTesteViaWeb();
    debugServer.send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Dados do teste limpos\"}");
  });

  // Dataset completo em JSON para o gráfico PWM x Frequência
  debugServer.on("/api/debug/dados", HTTP_GET, []() {
    debugRecorder.enviarJson(debugServer);
  });

  // Download direto do CSV (compatível com PC, Android e iOS)
  debugServer.on("/api/debug/csv", HTTP_GET, []() {
    debugRecorder.enviarCsv(debugServer);
  });

  // Escaneamento Wi-Fi STA (fora de gravação)
  debugServer.on("/api/wifi/scan", HTTP_GET, []() {
    if (debugRecorder.recording) {
      debugServer.send(409, "application/json", "{\"status\":\"busy\",\"networks\":[]}");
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
    debugServer.send(200, "application/json", json);
  });

  // Conexão Wi-Fi STA opcional (reutiliza credenciais NVS 'adastra_net')
  debugServer.on("/api/wifi/connect", HTTP_POST, []() {
    String body = debugServer.arg("plain");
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

    if (ssid.length() > 0) {
      debugPrefs.begin("adastra_net", false);
      debugPrefs.putString("ssid", ssid);
      if (pass.length() > 0) debugPrefs.putString("pass", pass);
      debugPrefs.end();

      WiFi.begin(ssid.c_str(), pass.c_str());
      unsigned long t0 = millis();
      while (WiFi.status() != WL_CONNECTED && (millis() - t0 < 5500)) {
        delay(200);
      }
    }

    String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "Desconectado";
    String resp = "{\"status\":\"ok\",\"staIp\":\"" + ipStr + "\",\"msg\":\"Status STA: " + ipStr + "\"}";
    debugServer.send(200, "application/json", resp);
  });

  // Catch-all Captive Portal
  debugServer.onNotFound([]() {
    handleDebugCaptiveRedirect();
  });

  debugServer.begin();
}

static void debugWebServerTaskCore0(void *pvParameters) {
  for (;;) {
    debugDns.processNextRequest();
    debugServer.handleClient();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

inline void iniciarServidorDebugWebCore0() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(DEBUG_AP_SSID, DEBUG_AP_PASS);
  IPAddress apIP = WiFi.softAPIP();

  Serial.print("[WI-FI AP] SSID: ");
  Serial.print(DEBUG_AP_SSID);
  Serial.print(" | Senha: ");
  Serial.print(DEBUG_AP_PASS);
  Serial.print(" | IP: ");
  Serial.println(apIP);

  debugDns.setErrorReplyCode(DNSReplyCode::NoError);
  debugDns.start(DEBUG_DNS_PORT, "*", apIP);

  if (MDNS.begin("bancada")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("[mDNS] Ativo em: http://bancada.local/debug");
  }

  // Reconecta automaticamente se já houver rede STA salva na NVS
  debugPrefs.begin("adastra_net", true);
  String ssid = debugPrefs.getString("ssid", "");
  String pass = debugPrefs.getString("pass", "");
  debugPrefs.end();

  if (ssid.length() > 0) {
    Serial.print("[WI-FI STA] Tentando reconectar a: ");
    Serial.println(ssid);
    WiFi.begin(ssid.c_str(), pass.c_str());
  }

  configurarRotasDebugWeb();

  xTaskCreatePinnedToCore(
    debugWebServerTaskCore0,
    "DebugWebCore0",
    8192,
    NULL,
    1,
    NULL,
    0
  );
}

#endif
