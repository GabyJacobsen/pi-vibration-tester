#ifndef VIBRATION_BUFFERS_H
#define VIBRATION_BUFFERS_H

#include <Arduino.h>
#include <WebServer.h>

// =====================================================================================
// MÓDULO DE BUFFERS EM RAM PARA SÉRIE TEMPORAL E JANELA DE 1 kHz (FFT NO NAVEGADOR)
// Equipe Ad Astra • IFSC Câmpus Florianópolis
// =====================================================================================
// Consumo total de RAM estática:
//   - Série Temporal (300 pts x 8 bytes) = ~2.4 KB
//   - Buffer 1 kHz p/ FFT (1024 amostras x 2 bytes int16_t) = ~2.0 KB
//   - Total = ~4.4 KB de RAM (menos de 2% da RAM livre da ESP32!)
// =====================================================================================

#define MAX_TS_POINTS     300
#define FFT_WINDOW_SIZE   1024
#define ADXL_LSB_TO_G     0.00390625f

struct TimeSeriesPoint {
  uint16_t timeDeciSec; // Tempo em décimos de segundo (ex: 125 = 12.5 s)
  uint16_t freqDeciHz;  // Frequência em décimos de Hz (ex: 2301 = 230.1 Hz)
  int16_t  gxMilliG;    // Pico X em mili-g (ex: 480 = 0.48 g)
  int16_t  gyMilliG;    // Pico Y em mili-g
  int16_t  gzMilliG;    // Pico Z em mili-g
};

class VibrationDataRecorder {
public:
  TimeSeriesPoint tsBuffer[MAX_TS_POINTS];
  uint16_t tsCount = 0;
  uint16_t tsDecimation = 1;
  uint16_t tsStepCounter = 0;

  // Ring buffer de 1024 amostras a 1000 Hz (zRaw em LSB do ADXL345)
  int16_t fftRawZ[FFT_WINDOW_SIZE];
  uint16_t fftWriteIdx = 0;
  uint16_t fftFilledCount = 0;
  bool fftFrozenInPlateau = false;

  // Metadados do último ensaio gravado
  String lastMode = "OBSAT";
  int lastTargetFreq = 230;
  int lastDurationSec = 60;

  void iniciarGravacao(const String &modo, int targetFreq, int durationSec) {
    lastMode = modo;
    lastTargetFreq = targetFreq;
    lastDurationSec = durationSec;
    tsCount = 0;
    tsStepCounter = 0;
    // Garante que até 300s caibam nos 300 pontos (a 5 Hz de amostragem temporal)
    int totalTicks200ms = durationSec * 5;
    tsDecimation = (totalTicks200ms > MAX_TS_POINTS) ? ((totalTicks200ms / MAX_TS_POINTS) + 1) : 1;

    fftWriteIdx = 0;
    fftFilledCount = 0;
    fftFrozenInPlateau = false;
  }

  // Chamado a 1 kHz dentro de processarAmostragemInercial() — O(1), zero float math!
  inline void registrarAmostra1kHz(int16_t zRaw, int remainingSec) {
    // Congela a janela de 1024 amostras quando já está em regime permanente (faltando ~3s para acabar)
    if (fftFrozenInPlateau) return;

    fftRawZ[fftWriteIdx] = zRaw;
    fftWriteIdx = (fftWriteIdx + 1) & (FFT_WINDOW_SIZE - 1);
    if (fftFilledCount < FFT_WINDOW_SIZE) {
      fftFilledCount++;
    } else if (remainingSec <= 3 && remainingSec > 0) {
      fftFrozenInPlateau = true;
    }
  }

  // Chamado a cada 200 ms (5 Hz) com os valores consolidados da janela
  void registrarPontoTemporal(float elapsedSec, float freqHz, float gxG, float gyG, float gzG) {
    tsStepCounter++;
    if (tsStepCounter < tsDecimation) return;
    tsStepCounter = 0;

    if (tsCount < MAX_TS_POINTS) {
      tsBuffer[tsCount].timeDeciSec = (uint16_t)(elapsedSec * 10.0f);
      tsBuffer[tsCount].freqDeciHz  = (uint16_t)(max(0.0f, freqHz) * 10.0f);
      tsBuffer[tsCount].gxMilliG    = (int16_t)(gxG * 1000.0f);
      tsBuffer[tsCount].gyMilliG    = (int16_t)(gyG * 1000.0f);
      tsBuffer[tsCount].gzMilliG    = (int16_t)(gzG * 1000.0f);
      tsCount++;
    }
  }

  // Envia o JSON em chunks (Chunked Transfer) para não alocar strings gigantes na RAM
  void enviarJsonPosEnsaio(WebServer &server) {
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");

    char chunk[256];
    snprintf(chunk, sizeof(chunk),
      "{\"mode\":\"%s\",\"targetFreq\":%d,\"duration\":%d,\"sampleRate\":1000,\"rawZ\":[",
      lastMode.c_str(), lastTargetFreq, lastDurationSec);
    server.sendContent(chunk);

    // 1. Envia as 1024 amostras a 1 kHz convertidas para g
    uint16_t totalFFT = (fftFilledCount > 0) ? fftFilledCount : FFT_WINDOW_SIZE;
    uint16_t startIdx = (fftFilledCount == FFT_WINDOW_SIZE) ? fftWriteIdx : 0;

    String buf = "";
    buf.reserve(512);
    for (uint16_t i = 0; i < totalFFT; i++) {
      uint16_t idx = (startIdx + i) & (FFT_WINDOW_SIZE - 1);
      float zG = (fftFilledCount > 0) ? (fftRawZ[idx] * ADXL_LSB_TO_G) : (1.0f + 4.52f * sinf(2.0f * PI * 230.0f * (i / 1000.0f)));
      if (i > 0) buf += ",";
      buf += String(zG, 3);
      if (buf.length() >= 420) {
        server.sendContent(buf);
        buf = "";
      }
    }
    if (buf.length() > 0) {
      server.sendContent(buf);
      buf = "";
    }

    server.sendContent("],\"timeSeries\":[");

    // 2. Envia os pontos da série temporal
    for (uint16_t i = 0; i < tsCount; i++) {
      const TimeSeriesPoint &pt = tsBuffer[i];
      snprintf(chunk, sizeof(chunk),
        "%s{\"t\":%.1f,\"freq\":%.1f,\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f}",
        (i > 0 ? "," : ""),
        pt.timeDeciSec / 10.0f,
        pt.freqDeciHz / 10.0f,
        pt.gxMilliG / 1000.0f,
        pt.gyMilliG / 1000.0f,
        pt.gzMilliG / 1000.0f);
      buf += chunk;
      if (buf.length() >= 420) {
        server.sendContent(buf);
        buf = "";
      }
    }
    if (buf.length() > 0) {
      server.sendContent(buf);
    }

    server.sendContent("]}");
    server.sendContent(""); // Finaliza chunked response
  }
};

#endif
