#ifndef VIBRATION_CONTROL_H
#define VIBRATION_CONTROL_H

#include <Arduino.h>
#include <math.h>

// =====================================================================================
// MÓDULO DE ESTIMAÇÃO ESPECTRAL (FFT 256 PTS) E CONTROLE 2-DOF COM SLEW-RATE LIMITER
// Bancada Inercial de Vibração OBSAT (0 a 233 Hz) — Equipe Ad Astra / IFSC
// =====================================================================================
// Projetado para unir física do atuador BLDC/ESC, processamento digital de sinais e
// proteção elétrica contra picos de corrente (inclusive em fontes 12V de baixa corrente).
// =====================================================================================

// -------------------------------------------------------------------------------------
// 1. PARÂMETROS CONFIGURÁVEIS DE SINTONIA E PROTEÇÃO (AJUSTÁVEIS NA BANCADA)
// -------------------------------------------------------------------------------------
static constexpr uint16_t CTRL_FFT_N              = 256;       // Janela FFT em tempo real (256 ms @ 1 kHz)
static constexpr float    CTRL_SAMPLE_RATE_HZ     = 1000.0f;   // Taxa de amostragem rígida (1 kHz)
static constexpr float    CTRL_ADXL_LSB_TO_G      = 0.00390625f; // ADXL345 +/-16g Full-Res (3.90625 mg/LSB)

// Faixa espectral útil e piso de ruído
static constexpr float    CTRL_FFT_MIN_FREQ_HZ    = 12.0f;     // Abaixo disso ignora drift/DC residual
static constexpr float    CTRL_FFT_MAX_FREQ_HZ    = 275.0f;    // Acima da faixa útil de operação (250 Hz + margem)
static constexpr float    CTRL_MIN_SPECTRAL_AMP_G = 0.06f;     // Piso mínimo de energia espectral (motor parado -> 0 Hz)
static constexpr float    CTRL_SUBHARM_RATIO      = 0.45f;     // Rejeição de 2º harmônico dominante
static constexpr float    CTRL_SUBHARM_MIN_G      = 0.08f;

// Limites de pulso PWM da ESC Unidirecional
static constexpr int      CTRL_MIN_PULSE_US       = 1000;      // Motor parado / repouso
static constexpr int      CTRL_SPIN_START_US      = 1060;      // Limiar suave onde o rotor começa a girar
static constexpr int      CTRL_MAX_PULSE_US       = 1750;      // Teto de segurança (75% acelerador)

// Limites de taxa de variação do PWM (Slew-Rate Limiter — proteção anti-pico de corrente)
// DICA: Para fonte 12V/2A manter SLEW_UP_US_PER_S entre 12 e 18 us/s.
//       Quando migrar para fonte 12V/5A-10A, pode aumentar para 25-35 us/s.
static constexpr float    SLEW_RAMP_ARM_US_PER_S  = 80.0f;     // Rampa 1000 -> 1060 us (~0,75 s, rotor ainda sem carga)
static constexpr float    SLEW_UP_US_PER_S        = 15.0f;     // Aceleração com carga: máx +15 us/s
static constexpr float    SLEW_DOWN_US_PER_S      = 25.0f;     // Desaceleração em controle: máx -25 us/s
static constexpr float    SLEW_STOP_DOWN_US_PER_S = 140.0f;    // Desaceleração suave ao término normal do ensaio

// Sintonia da malha fechada (executada 1x por janela FFT ~256 ms)
static constexpr float    CTRL_KI_US_PER_HZ_S     = 0.25f;     // Ganho integrador suave em patamar [us / (Hz * s)]
static constexpr float    CTRL_KI_RAMP_US_PER_HZ_S = 0.55f;    // Ganho de rastreamento em rampa contínua [us / (Hz * s)]
static constexpr float    CTRL_KP_TRIM_US_PER_HZ  = 0.04f;     // Amortecimento proporcional muito leve [us / Hz]
static constexpr float    CTRL_MAX_STEP_UP_US     = 4.0f;      // Máximo avanço de alvo por janela (~256 ms)
static constexpr float    CTRL_MAX_STEP_DOWN_US   = 5.0f;      // Máximo recuo de alvo por janela (~256 ms)

// Banda morta com histerese (congela o PWM ao estabilizar, eliminando hunting)
static constexpr float    CTRL_DEADBAND_ENTER_HZ  = 2.0f;      // Entra em trava (LOCK) quando |erro| <= 2.0 Hz
static constexpr float    CTRL_DEADBAND_EXIT_HZ   = 3.5f;      // Só destrava se |erro| > 3.5 Hz por 2 janelas
static constexpr float    CTRL_RAMP_DEADBAND_HZ   = 1.5f;      // Banda reduzida no modo RAMPA contínua
static constexpr int      CTRL_EXIT_CONFIRM_WINS  = 2;         // Janelas consecutivas fora da banda para destravar

// Tabela de Feedforward calibrável (PWM vs Frequência real medida com comando 'CAL')
// Após medir os pontos na bancada via Serial ('CAL 1100', 'CAL 1150', etc.), atualize
// a tabela abaixo e altere USE_FEEDFORWARD_TABLE para true.
static constexpr bool     USE_FEEDFORWARD_TABLE   = false;
static constexpr float    CTRL_FF_TRIM_LIMIT_US   = 80.0f;     // Limite de correção da malha em torno do feedforward

struct PwmFreqPoint {
  float freqHz;
  float pwmUs;
};

static constexpr PwmFreqPoint FF_TABLE[] = {
  {  40.0f, 1075.0f },
  {  80.0f, 1100.0f },
  { 120.0f, 1135.0f },
  { 150.0f, 1165.0f },
  { 190.0f, 1215.0f },
  { 230.0f, 1275.0f }
};
static constexpr size_t FF_TABLE_LEN = sizeof(FF_TABLE) / sizeof(FF_TABLE[0]);

// =====================================================================================
// 2. ESTIMADOR ESPECTRAL EM TEMPO REAL (FFT RADIX-2 256 PTS + MEDIANA-3 + EMA)
// =====================================================================================
struct SpectralWindowResult {
  float freqRawHz;      // Pico FFT desta janela (com interpolação parabólica)
  float freqMedianaHz;  // Após filtro de mediana de 3 janelas
  float freqFiltradaHz; // Saída final filtrada para controle e telemetria
  float peakSpecAmpG;   // Amplitude espectral do pico fundamental (g)
  float gxPeakG;        // Pico AC no eixo X nesta janela (g)
  float gyPeakG;        // Pico AC no eixo Y nesta janela (g)
  float gzPeakG;        // Pico AC no eixo Z nesta janela (g)
};

class RealtimeFftEstimator {
public:
  void init() {
    hannSum = 0.0f;
    for (uint16_t n = 0; n < CTRL_FFT_N; n++) {
      float w = 0.5f * (1.0f - cosf((2.0f * (float)PI * (float)n) / (float)(CTRL_FFT_N - 1)));
      hannWin[n] = w;
      hannSum += w;
    }
    resetTudo();
  }

  void resetJanela() {
    sampleIdx = 0;
    xMinRaw = 32767;  xMaxRaw = -32768;
    yMinRaw = 32767;  yMaxRaw = -32768;
    zMinRaw = 32767;  zMaxRaw = -32768;
  }

  void resetFiltro() {
    histCount = 0;
    histIdx = 0;
    hist[0] = hist[1] = hist[2] = 0.0f;
    freqFiltrada = 0.0f;
    filtroInicializado = false;
  }

  void resetTudo() {
    resetJanela();
    resetFiltro();
  }

  // Chamado a 1 kHz — apenas operações inteiras O(1), sem float math!
  // Retorna true exatamente quando completa 256 amostras prontas para FFT.
  inline bool adicionarAmostra(int16_t xRaw, int16_t yRaw, int16_t zRaw) {
    if (xRaw < xMinRaw) xMinRaw = xRaw;
    if (xRaw > xMaxRaw) xMaxRaw = xRaw;
    if (yRaw < yMinRaw) yMinRaw = yRaw;
    if (yRaw > yMaxRaw) yMaxRaw = yRaw;
    if (zRaw < zMinRaw) zMinRaw = zRaw;
    if (zRaw > zMaxRaw) zMaxRaw = zRaw;

    zRawBuf[sampleIdx++] = zRaw;
    return (sampleIdx >= CTRL_FFT_N);
  }

  // Executa FFT Radix-2 (256 pts) + rejeição de 2º harmônico + interpolação parabólica
  // Tempo típico na ESP32 (240 MHz com FPU): ~0,5 ms.
  SpectralWindowResult processarJanela() {
    SpectralWindowResult res = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

    // 1. Picos AC triaxiais exatos (invariantes ao offset DC da gravidade)
    res.gxPeakG = (xMaxRaw > xMinRaw) ? ((float)(xMaxRaw - xMinRaw) * 0.5f * CTRL_ADXL_LSB_TO_G) : 0.0f;
    res.gyPeakG = (yMaxRaw > yMinRaw) ? ((float)(yMaxRaw - yMinRaw) * 0.5f * CTRL_ADXL_LSB_TO_G) : 0.0f;
    res.gzPeakG = (zMaxRaw > zMinRaw) ? ((float)(zMaxRaw - zMinRaw) * 0.5f * CTRL_ADXL_LSB_TO_G) : 0.0f;

    // 2. Remoção da componente DC de Z e aplicação da janela de Hann
    int32_t sumRawZ = 0;
    for (uint16_t n = 0; n < CTRL_FFT_N; n++) {
      sumRawZ += zRawBuf[n];
    }
    float meanZ = ((float)sumRawZ / (float)CTRL_FFT_N) * CTRL_ADXL_LSB_TO_G;

    for (uint16_t n = 0; n < CTRL_FFT_N; n++) {
      float zAC = ((float)zRawBuf[n] * CTRL_ADXL_LSB_TO_G) - meanZ;
      re[n] = zAC * hannWin[n];
      im[n] = 0.0f;
    }

    // 3. Permutação bit-reversal (Cooley-Tukey Radix-2 in-place)
    uint16_t j = 0;
    for (uint16_t i = 0; i < CTRL_FFT_N; i++) {
      if (i < j) {
        float tr = re[i]; re[i] = re[j]; re[j] = tr;
        float ti = im[i]; im[i] = im[j]; im[j] = ti;
      }
      uint16_t m = CTRL_FFT_N >> 1;
      while (m >= 1 && j >= m) {
        j -= m;
        m >>= 1;
      }
      j += m;
    }

    // 4. Estágios borboleta da FFT
    for (uint16_t len = 2; len <= CTRL_FFT_N; len <<= 1) {
      uint16_t half = len >> 1;
      float angle = (-2.0f * (float)PI) / (float)len;
      float wStepRe = cosf(angle);
      float wStepIm = sinf(angle);

      for (uint16_t i = 0; i < CTRL_FFT_N; i += len) {
        float wRe = 1.0f;
        float wIm = 0.0f;
        for (uint16_t k = 0; k < half; k++) {
          uint16_t evenIdx = i + k;
          uint16_t oddIdx  = i + k + half;

          float uRe = re[evenIdx];
          float uIm = im[evenIdx];
          float vRe = re[oddIdx] * wRe - im[oddIdx] * wIm;
          float vIm = re[oddIdx] * wIm + im[oddIdx] * wRe;

          re[evenIdx] = uRe + vRe;
          im[evenIdx] = uIm + vIm;
          re[oddIdx]  = uRe - vRe;
          im[oddIdx]  = uIm - vIm;

          float nextWRe = wRe * wStepRe - wIm * wStepIm;
          wIm = wRe * wStepIm + wIm * wStepRe;
          wRe = nextWRe;
        }
      }
    }

    // 5. Espectro de magnitudes (bins 0..N/2)
    constexpr uint16_t HALF_N = CTRL_FFT_N >> 1;
    const float binHz = CTRL_SAMPLE_RATE_HZ / (float)CTRL_FFT_N;
    uint16_t kMin = (uint16_t)ceilf(CTRL_FFT_MIN_FREQ_HZ / binHz);
    uint16_t kMax = (uint16_t)floorf(CTRL_FFT_MAX_FREQ_HZ / binHz);
    if (kMin < 2) kMin = 2;
    if (kMax >= HALF_N - 1) kMax = HALF_N - 2;

    float invScale = 2.0f / hannSum;
    for (uint16_t k = 0; k <= kMax + 1; k++) {
      mags[k] = sqrtf(re[k] * re[k] + im[k] * im[k]) * invScale;
    }

    // 6. Busca de pico fundamental na faixa útil
    uint16_t peakBin = kMin;
    float peakAmp = 0.0f;
    for (uint16_t k = kMin; k <= kMax; k++) {
      if (mags[k] > peakAmp) {
        peakAmp = mags[k];
        peakBin = k;
      }
    }

    res.peakSpecAmpG = peakAmp;

    if (peakAmp >= CTRL_MIN_SPECTRAL_AMP_G) {
      // Proteção contra travamento no 2º harmônico (se f/2 tiver energia forte, prefere f/2)
      if (peakBin >= (kMin * 2)) {
        uint16_t halfCenter = peakBin >> 1;
        uint16_t subStart = (halfCenter > kMin) ? (halfCenter - 1) : kMin;
        uint16_t subEnd   = (halfCenter + 1 <= kMax) ? (halfCenter + 1) : kMax;
        uint16_t bestSubBin = subStart;
        float bestSubAmp = 0.0f;
        for (uint16_t k = subStart; k <= subEnd; k++) {
          if (mags[k] > bestSubAmp) {
            bestSubAmp = mags[k];
            bestSubBin = k;
          }
        }
        if (bestSubAmp >= (peakAmp * CTRL_SUBHARM_RATIO) && bestSubAmp >= CTRL_SUBHARM_MIN_G) {
          peakBin = bestSubBin;
          res.peakSpecAmpG = bestSubAmp;
        }
      }

      // Interpolação parabólica nos 3 bins vizinhos (precisão sub-bin < 0.25 Hz)
      float a = mags[peakBin - 1];
      float b = mags[peakBin];
      float c = mags[peakBin + 1];
      float denom = a - 2.0f * b + c;
      float delta = 0.0f;
      if (fabsf(denom) > 1e-6f) {
        delta = 0.5f * (a - c) / denom;
        if (delta > 0.5f) delta = 0.5f;
        if (delta < -0.5f) delta = -0.5f;
      }
      res.freqRawHz = ((float)peakBin + delta) * binHz;
    } else {
      res.freqRawHz = 0.0f;
    }

    // 7. Filtro de Mediana de 3 janelas (rejeita spikes isolados)
    hist[histIdx] = res.freqRawHz;
    histIdx = (histIdx + 1) % 3;
    if (histCount < 3) histCount++;

    if (histCount < 3) {
      res.freqMedianaHz = res.freqRawHz;
    } else {
      res.freqMedianaHz = mediana3(hist[0], hist[1], hist[2]);
    }

    // 8. EMA suave (com queda imediata para 0 Hz se 2+ janelas consecutivas estiverem paradas)
    if (!filtroInicializado) {
      freqFiltrada = res.freqMedianaHz;
      filtroInicializado = true;
    } else if (res.freqMedianaHz <= 0.1f) {
      freqFiltrada = 0.0f;
    } else if (freqFiltrada <= 0.1f) {
      freqFiltrada = res.freqMedianaHz;
    } else {
      freqFiltrada = (0.55f * res.freqMedianaHz) + (0.45f * freqFiltrada);
    }

    res.freqFiltradaHz = freqFiltrada;

    // Prepara janela limpa para o próximo ciclo de 256 amostras
    resetJanela();
    return res;
  }

private:
  int16_t  zRawBuf[CTRL_FFT_N];
  float    hannWin[CTRL_FFT_N];
  float    re[CTRL_FFT_N];
  float    im[CTRL_FFT_N];
  float    mags[(CTRL_FFT_N >> 1) + 1];
  float    hannSum = 127.5f;

  uint16_t sampleIdx = 0;
  int16_t  xMinRaw = 32767, xMaxRaw = -32768;
  int16_t  yMinRaw = 32767, yMaxRaw = -32768;
  int16_t  zMinRaw = 32767, zMaxRaw = -32768;

  float    hist[3] = {0.0f, 0.0f, 0.0f};
  uint8_t  histIdx = 0;
  uint8_t  histCount = 0;
  float    freqFiltrada = 0.0f;
  bool     filtroInicializado = false;

  static inline float mediana3(float a, float b, float c) {
    if ((a >= b && a <= c) || (a <= b && a >= c)) return a;
    if ((b >= a && b <= c) || (b <= a && b >= c)) return b;
    return c;
  }
};

// =====================================================================================
// 3. CONTROLADOR 2-DOF (FEEDFORWARD + PI LENTO EM FLOAT + HISTERESE + SLEW-RATE)
// =====================================================================================
class EscFrequencyController {
public:
  void resetParado() {
    pulsoAlvoFloat     = (float)CTRL_MIN_PULSE_US;
    pulsoAplicadoFloat = (float)CTRL_MIN_PULSE_US;
    pulsoAplicadoInt   = CTRL_MIN_PULSE_US;
    trimIntegralFloat  = 0.0f;
    inDeadband         = false;
    outOfDeadbandCount = 0;
    paradaSuaveAtiva   = false;
    modoCalibracao     = false;
    ultimoSetpointHz   = 0.0f;
  }

  void iniciarEnsaio(float setpointInicialHz) {
    resetParado();
    ultimoSetpointHz = setpointInicialHz;
    if (USE_FEEDFORWARD_TABLE && setpointInicialHz >= 15.0f) {
      pulsoAlvoFloat = estimarFeedforwardUs(setpointInicialHz);
    } else {
      // Inicia mirando suavemente o limiar de giro (o Slew-Rate conduz 1000 -> 1060 us sem tranco)
      pulsoAlvoFloat = (float)CTRL_SPIN_START_US;
    }
  }

  void notificarTrocaPatamar(float novoSetpointHz) {
    inDeadband = false;
    outOfDeadbandCount = 0;
    ultimoSetpointHz = novoSetpointHz;
    if (USE_FEEDFORWARD_TABLE && novoSetpointHz >= 15.0f) {
      pulsoAlvoFloat = constrain(
        estimarFeedforwardUs(novoSetpointHz) + trimIntegralFloat,
        (float)CTRL_SPIN_START_US,
        (float)CTRL_MAX_PULSE_US
      );
    }
  }

  // Modo de calibração segura em malha aberta (via comando Serial 'CAL <pwm>')
  void iniciarCalibracaoManual(int pwmAlvoUs) {
    modoCalibracao   = true;
    paradaSuaveAtiva = false;
    inDeadband       = true;
    pulsoAlvoFloat   = (float)constrain(pwmAlvoUs, CTRL_MIN_PULSE_US, CTRL_MAX_PULSE_US);
  }

  // Desaceleração suave no encerramento normal do ensaio (não usada no E-STOP)
  void iniciarParadaSuave() {
    modoCalibracao   = false;
    paradaSuaveAtiva = true;
    inDeadband       = false;
    pulsoAlvoFloat   = (float)CTRL_MIN_PULSE_US;
  }

  // Corte instantâneo exclusivo de segurança (E-STOP / Watchdog)
  int corteEmergenciaImediato() {
    resetParado();
    return CTRL_MIN_PULSE_US;
  }

  // Executa 1 iteração da malha fechada (sincronizada 1:1 com a janela FFT de ~256 ms)
  void atualizarMalha(float setpointHz, float freqMedidaHz, float dtSec, bool isContinuousRamp) {
    if (paradaSuaveAtiva || modoCalibracao) return;

    // Caso o setpoint desça abaixo da frequência mínima operacional (ex.: final da rampa 30%)
    if (setpointHz < 15.0f) {
      inDeadband = false;
      outOfDeadbandCount = 0;
      pulsoAlvoFloat = (float)CTRL_MIN_PULSE_US;
      return;
    }

    // Se ainda estamos na rampa inicial abaixo do limiar de giro (1000 -> 1060 us), aguarda o Slew-Rate
    if (pulsoAplicadoFloat < (float)(CTRL_SPIN_START_US - 2)) {
      return;
    }

    float erro = setpointHz - freqMedidaHz;
    float absErro = fabsf(erro);

    // 1. Gestão de Zona Morta com Histerese (congela PWM em regime permanente)
    if (isContinuousRamp) {
      inDeadband = (absErro <= CTRL_RAMP_DEADBAND_HZ);
      outOfDeadbandCount = 0;
    } else {
      if (inDeadband) {
        if (absErro > CTRL_DEADBAND_EXIT_HZ) {
          outOfDeadbandCount++;
          if (outOfDeadbandCount >= CTRL_EXIT_CONFIRM_WINS) {
            inDeadband = false;
            outOfDeadbandCount = 0;
          }
        } else {
          outOfDeadbandCount = 0;
        }
      } else {
        if (absErro <= CTRL_DEADBAND_ENTER_HZ) {
          inDeadband = true;
          outOfDeadbandCount = 0;
        }
      }
    }

    // Se travado na zona morta e sem feedforward ativo em rampa, mantém PWM 100% imóvel
    if (inDeadband && !isContinuousRamp) {
      return;
    }

    // 2. Cálculo da ação de controle com Anti-Windup de taxa
    float kiAtivo = isContinuousRamp ? CTRL_KI_RAMP_US_PER_HZ_S : CTRL_KI_US_PER_HZ_S;
    if (USE_FEEDFORWARD_TABLE) {
      float ffUs = estimarFeedforwardUs(setpointHz);
      float alvoAtual = constrain(ffUs + trimIntegralFloat, (float)CTRL_SPIN_START_US, (float)CTRL_MAX_PULSE_US);

      // Só integra trim quando o atuador já alcançou o alvo (evita windup durante rampa de Slew-Rate)
      if (!inDeadband && fabsf(alvoAtual - pulsoAplicadoFloat) <= 3.5f) {
        float dTrim = constrain(kiAtivo * erro * dtSec, -CTRL_MAX_STEP_DOWN_US, CTRL_MAX_STEP_UP_US);
        trimIntegralFloat = constrain(trimIntegralFloat + dTrim, -CTRL_FF_TRIM_LIMIT_US, CTRL_FF_TRIM_LIMIT_US);
      }

      float pTerm = inDeadband ? 0.0f : constrain(CTRL_KP_TRIM_US_PER_HZ * erro, -2.0f, 2.0f);
      pulsoAlvoFloat = constrain(ffUs + trimIntegralFloat + pTerm, (float)CTRL_SPIN_START_US, (float)CTRL_MAX_PULSE_US);
    } else {
      // Sem tabela de feedforward: integrador lento em float + anti-windup por rastreamento do atuador
      if (!inDeadband) {
        float dU = kiAtivo * erro * dtSec;
        dU = constrain(dU, -CTRL_MAX_STEP_DOWN_US, CTRL_MAX_STEP_UP_US);

        // Anti-windup de taxa: mantém alvo ancorado próximo ao pulso efetivamente aplicado pelo Slew-Rate
        float baseUs = pulsoAlvoFloat;
        if (baseUs > pulsoAplicadoFloat + CTRL_MAX_STEP_UP_US) {
          baseUs = pulsoAplicadoFloat + CTRL_MAX_STEP_UP_US;
        } else if (baseUs < pulsoAplicadoFloat - CTRL_MAX_STEP_DOWN_US) {
          baseUs = pulsoAplicadoFloat - CTRL_MAX_STEP_DOWN_US;
        }

        pulsoAlvoFloat = constrain(baseUs + dU, (float)CTRL_SPIN_START_US, (float)CTRL_MAX_PULSE_US);
      }
    }

    ultimoSetpointHz = setpointHz;
  }

  // Executa a cada 20 ms (50 Hz, sincronizado com PWM da ESC) — proteção rígida anti-pico de corrente!
  int atualizarSlewRate(float dtSec) {
    float diff = pulsoAlvoFloat - pulsoAplicadoFloat;

    if (diff > 0.0f) {
      // Abaixo do limiar de giro (1000..1060 us) sobe a 80 us/s (~0,75s); acima disso aplica limite estrito de corrente
      float rateUp = (pulsoAplicadoFloat < (float)CTRL_SPIN_START_US) ? SLEW_RAMP_ARM_US_PER_S : SLEW_UP_US_PER_S;
      float maxStep = rateUp * dtSec;
      pulsoAplicadoFloat += (diff < maxStep) ? diff : maxStep;
    } else if (diff < 0.0f) {
      float rateDown = paradaSuaveAtiva ? SLEW_STOP_DOWN_US_PER_S : SLEW_DOWN_US_PER_S;
      float maxStep = rateDown * dtSec;
      pulsoAplicadoFloat -= ((-diff) < maxStep) ? (-diff) : maxStep;
    }

    pulsoAplicadoFloat = constrain(pulsoAplicadoFloat, (float)CTRL_MIN_PULSE_US, (float)CTRL_MAX_PULSE_US);
    pulsoAplicadoInt = (int)lroundf(pulsoAplicadoFloat);
    return pulsoAplicadoInt;
  }

  bool paradaSuaveConcluida() const {
    return paradaSuaveAtiva && (pulsoAplicadoInt <= CTRL_MIN_PULSE_US);
  }

  bool estaTravadoEmRegime() const { return inDeadband; }
  bool estaEmCalibracao() const    { return modoCalibracao; }
  float obterPulsoAlvoFloat() const { return pulsoAlvoFloat; }
  int   obterPulsoAplicado() const  { return pulsoAplicadoInt; }

  static float estimarFeedforwardUs(float freqHz) {
    if (freqHz <= FF_TABLE[0].freqHz) {
      return FF_TABLE[0].pwmUs;
    }
    for (size_t i = 0; i < FF_TABLE_LEN - 1; i++) {
      if (freqHz <= FF_TABLE[i + 1].freqHz) {
        float t = (freqHz - FF_TABLE[i].freqHz) / (FF_TABLE[i + 1].freqHz - FF_TABLE[i].freqHz);
        return FF_TABLE[i].pwmUs + t * (FF_TABLE[i + 1].pwmUs - FF_TABLE[i].pwmUs);
      }
    }
    return FF_TABLE[FF_TABLE_LEN - 1].pwmUs;
  }

private:
  float pulsoAlvoFloat     = (float)CTRL_MIN_PULSE_US;
  float pulsoAplicadoFloat = (float)CTRL_MIN_PULSE_US;
  int   pulsoAplicadoInt   = CTRL_MIN_PULSE_US;
  float trimIntegralFloat  = 0.0f;
  bool  inDeadband         = false;
  int   outOfDeadbandCount = 0;
  bool  paradaSuaveAtiva   = false;
  bool  modoCalibracao     = false;
  float ultimoSetpointHz   = 0.0f;
};

#endif
