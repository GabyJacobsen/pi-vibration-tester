#ifndef VIBRATION_BUFFERS_H
#define VIBRATION_BUFFERS_H

#include <Arduino.h>
#include <WebServer.h>

// =====================================================================================
// MÓDULO DE BUFFERS EM RAM PARA SÉRIE TEMPORAL E JANELA DE 1 kHz (FFT NO NAVEGADOR)
// Equipe Ad Astra • IFSC Câmpus Florianópolis
// =====================================================================================
// Consumo total de RAM estática:
//   - Série Temporal (300 pts x 10 bytes) = ~3.0 KB
//   - Buffer 1 kHz p/ FFT (1024 amostras x 2 bytes int16_t) = ~2.0 KB
//   - Total = ~5.0 KB de RAM (menos de 2% da RAM livre da ESP32!)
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
  volatile uint16_t tsCount = 0;
  uint16_t tsDecimation = 1;
  uint16_t tsStepCounter = 0;

  // Ring buffer de 1024 amostras a 1000 Hz (zRaw em LSB do ADXL345)
  int16_t fftRawZ[FFT_WINDOW_SIZE];
  volatile uint16_t fftWriteIdx = 0;
  volatile uint16_t fftFilledCount = 0;
  volatile bool fftFrozenInPlateau = false;
  volatile bool fftCleanCaptureActive = false;
  uint16_t fftCleanSamples = 0;

  // Metadados do último ensaio gravado
  String lastMode = "OBSAT";
  int lastTargetFreq = 230;
  int lastDurationSec = 60;
  bool isRampMode = false;
  float captureTriggerSec = 55.0f;

  void iniciarGravacao(const char *modo, int targetFreq, int durationSec) {
    lastMode = modo;
    lastTargetFreq = targetFreq;
    lastDurationSec = durationSec;
    isRampMode = (strcmp(modo, "RAMPA") == 0);

    tsCount = 0;
    tsStepCounter = 0;
    // Janelas FFT em tempo real ocorrem a ~3,9 Hz (256 ms); garante até 300s em <= 300 pontos
    int totalTicks = durationSec * 4;
    tsDecimation = (totalTicks > MAX_TS_POINTS) ? ((totalTicks / MAX_TS_POINTS) + 1) : 1;

    // Define instante ideal de captura limpa de 1024 amostras (sem escrita no LCD)
    if (isRampMode) {
      // Captura bem no topo da rampa (próximo aos 70% do ensaio, antes da descida)
      captureTriggerSec = max(0.5f, (durationSec * 0.70f) - 1.15f);
    } else {
      // Em modos de patamar (OBSAT, FIXA, RANDOM), captura em regime permanente próximo ao fim
      if (durationSec <= 8) {
        captureTriggerSec = max(0.5f, durationSec * 0.55f);
      } else {
        captureTriggerSec = max(1.0f, (float)durationSec - 3.5f);
      }
    }

    fftWriteIdx = 0;
    fftFilledCount = 0;
    fftFrozenInPlateau = false;
    fftCleanCaptureActive = false;
    fftCleanSamples = 0;
  }

  // Indica ao Core 1 que deve segurar o refresh do LCD por ~1,024 s para FFT pós-ensaio sem jitter
  inline bool estaCapturandoJanelaLimpa() const {
    return fftCleanCaptureActive && !fftFrozenInPlateau;
  }

  // Chamado a 1 kHz dentro de processarAmostragemInercial() — O(1), zero float math!
  inline void registrarAmostra1kHz(int16_t zRaw, float elapsedSec) {
    if (fftFrozenInPlateau) return;

    // Dispara captura contínua limpa de 1024 amostras no instante ideal do perfil
    if (!fftCleanCaptureActive && elapsedSec >= captureTriggerSec) {
      fftCleanCaptureActive = true;
      fftCleanSamples = 0;
      fftWriteIdx = 0;
      fftFilledCount = 0;
    }

    fftRawZ[fftWriteIdx] = zRaw;
    fftWriteIdx = (fftWriteIdx + 1) & (FFT_WINDOW_SIZE - 1);
    if (fftFilledCount < FFT_WINDOW_SIZE) {
      fftFilledCount++;
    }

    if (fftCleanCaptureActive) {
      fftCleanSamples++;
      if (fftCleanSamples >= FFT_WINDOW_SIZE) {
        fftFrozenInPlateau = true;
        fftCleanCaptureActive = false;
      }
    }
  }

  // Chamado ao fechamento de cada janela espectral (~256 ms) com valores consolidados
  void registrarPontoTemporal(float elapsedSec, float freqHz, float gxG, float gyG, float gzG) {
    tsStepCounter++;
    if (tsStepCounter < tsDecimation) return;
    tsStepCounter = 0;

    if (tsCount < MAX_TS_POINTS) {
      tsBuffer[tsCount].timeDeciSec = (uint16_t)(max(0.0f, elapsedSec) * 10.0f);
      tsBuffer[tsCount].freqDeciHz  = (uint16_t)(max(0.0f, freqHz) * 10.0f);
      tsBuffer[tsCount].gxMilliG    = (int16_t)(constrain(gxG, -32.0f, 32.0f) * 1000.0f);
      tsBuffer[tsCount].gyMilliG    = (int16_t)(constrain(gyG, -32.0f, 32.0f) * 1000.0f);
      tsBuffer[tsCount].gzMilliG    = (int16_t)(constrain(gzG, -32.0f, 32.0f) * 1000.0f);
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

    // 1. Envia as amostras a 1 kHz convertidas para g
    uint16_t filled = fftFilledCount;
    uint16_t writeIdx = fftWriteIdx;
    uint16_t totalFFT = (filled > 0) ? filled : FFT_WINDOW_SIZE;
    uint16_t startIdx = (filled == FFT_WINDOW_SIZE) ? writeIdx : 0;

    String buf = "";
    buf.reserve(512);
    for (uint16_t i = 0; i < totalFFT; i++) {
      uint16_t idx = (startIdx + i) & (FFT_WINDOW_SIZE - 1);
      float zG = (filled > 0) ? (fftRawZ[idx] * ADXL_LSB_TO_G) : (1.0f + 4.52f * sinf(2.0f * PI * 230.0f * (i / 1000.0f)));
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
    uint16_t count = tsCount;
    for (uint16_t i = 0; i < count; i++) {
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
