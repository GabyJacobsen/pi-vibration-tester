#ifndef DEBUG_BUFFER_H
#define DEBUG_BUFFER_H

#include <Arduino.h>
#include <WebServer.h>
#include <freertos/semphr.h>

// =====================================================================================
// BUFFER EM RAM PARA GRAVAÇÃO DE ENSAIO DE CARACTERIZAÇÃO (PWM x FREQUÊNCIA)
// Equipe Ad Astra • IFSC Câmpus Florianópolis
// =====================================================================================
// Cada amostra ocupa 14 bytes:
//   1500 amostras x 14 bytes = ~21 KB de RAM (menos de 10% da RAM livre da ESP32).
//   A 5 Hz (200 ms), suporta 300 segundos (5 min) contínuos antes de compactar 2:1.
// =====================================================================================

#define MAX_DEBUG_SAMPLES 1500

struct DebugSample {
  uint16_t timeDeciSec; // Tempo decorrido em décimos de segundo (ex: 125 = 12.5 s)
  uint16_t pwmUs;       // Pulso PWM enviado à ESC em microssegundos (1000..2000)
  uint16_t freqDeciHz;  // Frequência medida pelo ADXL345 em décimos de Hz
  int16_t  gxMilliG;    // Aceleração pico eixo X em milli-g
  int16_t  gyMilliG;    // Aceleração pico eixo Y em milli-g
  int16_t  gzMilliG;    // Aceleração pico eixo Z em milli-g
  uint8_t  marked;      // 1 = ponto marcado manualmente em regime permanente, 0 = contínuo
  uint8_t  reserved;
};

class DebugTestRecorder {
public:
  DebugSample samples[MAX_DEBUG_SAMPLES];
  volatile uint16_t count = 0;
  volatile uint16_t decimation = 1;
  volatile uint16_t stepCounter = 0;
  volatile bool recording = false;
  volatile bool hasFinishedTest = false;
  unsigned long startMs = 0;
  float lastDurationSec = 0.0f;
  SemaphoreHandle_t mutex = nullptr;

  void begin() {
    if (mutex == nullptr) {
      mutex = xSemaphoreCreateMutex();
    }
  }

  void iniciar() {
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    count = 0;
    decimation = 1;
    stepCounter = 0;
    startMs = millis();
    lastDurationSec = 0.0f;
    recording = true;
    hasFinishedTest = false;
    if (mutex) xSemaphoreGive(mutex);
  }

  void finalizar() {
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    if (recording) {
      lastDurationSec = (millis() - startMs) / 1000.0f;
    }
    recording = false;
    hasFinishedTest = (count > 0);
    if (mutex) xSemaphoreGive(mutex);
  }

  void limpar() {
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    count = 0;
    decimation = 1;
    stepCounter = 0;
    recording = false;
    hasFinishedTest = false;
    lastDurationSec = 0.0f;
    if (mutex) xSemaphoreGive(mutex);
  }

  float obterTempoDecorridoSeg() const {
    if (recording) {
      return (millis() - startMs) / 1000.0f;
    }
    return lastDurationSec;
  }

  // Registra uma amostra periódica (ou um ponto marcado manualmente com forceMark=true)
  void registrar(int pwmUs, float freqHz, float gxG, float gyG, float gzG, bool forceMark = false) {
    if (!recording && !forceMark) return;
    if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(10)) != pdTRUE) return;

    if (!forceMark) {
      stepCounter++;
      if (stepCounter < decimation) {
        if (mutex) xSemaphoreGive(mutex);
        return;
      }
      stepCounter = 0;
    }

    // Se o buffer encher, compacta 2:1 preservando pontos marcados e dobra a decimação
    if (count >= MAX_DEBUG_SAMPLES) {
      uint16_t writeIdx = 0;
      for (uint16_t i = 0; i < count; i += 2) {
        if (i + 1 < count && samples[i + 1].marked && !samples[i].marked) {
          samples[writeIdx++] = samples[i + 1];
        } else {
          samples[writeIdx++] = samples[i];
        }
      }
      count = writeIdx;
      decimation = min((uint16_t)16, (uint16_t)(decimation * 2));
    }

    float elapsedSec = recording ? ((millis() - startMs) / 1000.0f) : lastDurationSec;
    uint32_t deciSec = (uint32_t)(elapsedSec * 10.0f);
    if (deciSec > 65535) deciSec = 65535;

    float clampedFreq = max(0.0f, min(6500.0f, freqHz));

    DebugSample &s = samples[count++];
    s.timeDeciSec = (uint16_t)deciSec;
    s.pwmUs       = (uint16_t)constrain(pwmUs, 1000, 2000);
    s.freqDeciHz  = (uint16_t)(clampedFreq * 10.0f);
    s.gxMilliG    = (int16_t)constrain((int)(gxG * 1000.0f), -32000, 32000);
    s.gyMilliG    = (int16_t)constrain((int)(gyG * 1000.0f), -32000, 32000);
    s.gzMilliG    = (int16_t)constrain((int)(gzG * 1000.0f), -32000, 32000);
    s.marked      = forceMark ? 1 : 0;
    s.reserved    = 0;

    lastDurationSec = elapsedSec;

    if (mutex) xSemaphoreGive(mutex);
  }

  // Envia o dataset completo em JSON via Chunked Transfer (zero alocação pesada)
  void enviarJson(WebServer &server) {
    uint16_t total = 0;
    float durSec = 0.0f;
    bool recNow = false;
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    total = count;
    durSec = obterTempoDecorridoSeg();
    recNow = recording;
    if (mutex) xSemaphoreGive(mutex);

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");

    char header[160];
    snprintf(header, sizeof(header),
      "{\"recording\":%s,\"count\":%u,\"duration\":%.1f,\"samples\":[",
      recNow ? "true" : "false", total, durSec);
    server.sendContent(header);

    String chunk;
    chunk.reserve(512);
    char line[128];

    for (uint16_t i = 0; i < total; i++) {
      DebugSample s;
      if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
      if (i >= count) {
        if (mutex) xSemaphoreGive(mutex);
        break;
      }
      s = samples[i];
      if (mutex) xSemaphoreGive(mutex);

      float pct = (s.pwmUs - 1000) / 10.0f;
      snprintf(line, sizeof(line),
        "%s{\"t\":%.1f,\"pwm\":%u,\"pct\":%.1f,\"freq\":%.1f,\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f,\"m\":%u}",
        (i > 0 ? "," : ""),
        s.timeDeciSec / 10.0f,
        s.pwmUs,
        pct,
        s.freqDeciHz / 10.0f,
        s.gxMilliG / 1000.0f,
        s.gyMilliG / 1000.0f,
        s.gzMilliG / 1000.0f,
        s.marked);

      chunk += line;
      if (chunk.length() >= 420) {
        server.sendContent(chunk);
        chunk = "";
      }
    }

    if (chunk.length() > 0) {
      server.sendContent(chunk);
    }

    server.sendContent("]}");
    server.sendContent("");
  }

  // Envia o CSV diretamente pela ESP32 (download nativo confiável em PC e Celular)
  void enviarCsv(WebServer &server) {
    uint16_t total = 0;
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    total = count;
    if (mutex) xSemaphoreGive(mutex);

    server.sendHeader("Content-Disposition", "attachment; filename=\"teste_debug_pwm_freq.csv\"");
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/csv; charset=utf-8", "");

    server.sendContent("tempo_s,pwm_us,pwm_pct,frequencia_hz,acel_x_g,acel_y_g,acel_z_g,ponto_marcado\n");

    String chunk;
    chunk.reserve(512);
    char line[96];

    for (uint16_t i = 0; i < total; i++) {
      DebugSample s;
      if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
      if (i >= count) {
        if (mutex) xSemaphoreGive(mutex);
        break;
      }
      s = samples[i];
      if (mutex) xSemaphoreGive(mutex);

      float pct = (s.pwmUs - 1000) / 10.0f;
      snprintf(line, sizeof(line),
        "%.1f,%u,%.1f,%.1f,%.2f,%.2f,%.2f,%u\n",
        s.timeDeciSec / 10.0f,
        s.pwmUs,
        pct,
        s.freqDeciHz / 10.0f,
        s.gxMilliG / 1000.0f,
        s.gyMilliG / 1000.0f,
        s.gzMilliG / 1000.0f,
        s.marked);

      chunk += line;
      if (chunk.length() >= 420) {
        server.sendContent(chunk);
        chunk = "";
      }
    }

    if (chunk.length() > 0) {
      server.sendContent(chunk);
    }

    server.sendContent("");
  }
};

#endif
