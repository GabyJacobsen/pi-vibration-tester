# 🚀 Guia de Desenvolvimento de Firmware com PlatformIO (VS Code)

Documentação técnica para compilação, upload e monitoramento do firmware da **Bancada Vibratória de Qualificação (0–233 Hz)** da equipe **Ad Astra (IFSC / OBSAT)** utilizando o ambiente **PlatformIO IDE** no Visual Studio Code.

---

## 📌 Versão Atual do Código (`src/main.cpp`)

* **Versão Implementada:** `v1.0.0`
* **Tipo de Controle:** **Ensaio 01 — ESC Unidirecional** (Pulso de 1000 µs a 2000 µs, armamento em 1000 µs).
* **Equivalente na Arduino IDE:** [`firmware/arduino/calibration-and-tests/01_esc_unidirectional/01_esc_unidirectional.ino`](../arduino/calibration-and-tests/01_esc_unidirectional/01_esc_unidirectional.ino).
* **Finalidade:** Primeiro ensaio de bancada para acionamento e validação de RPM dos motores brushless 1806 operando em rotação direta.


## 📌 1. Estrutura do Projeto

O projeto segue a estrutura padrão do PlatformIO para controle de versão:

```text
firmware/
├── .pio/                  # Arquivos temporários e bibliotecas baixadas (ignorado pelo Git)
├── include/               # Arquivos de cabeçalho (.h / .hpp)
├── lib/                   # Bibliotecas privadas locais do projeto
├── src/
│   └── main.cpp           # Código-fonte principal do controle da bancada
├── test/                  # Testes unitários (opcional)
├── platformio.ini         # Arquivo de configuração de build e dependências
└── README.md              # Este guia de operação
```

---

## ⚙️ 2. Configuração do `platformio.ini`

O arquivo `platformio.ini` na raiz do diretório do firmware gerencia automaticamente os pacotes da Espressif, a velocidade de gravação, os modos de barramento de memória e as dependências externas. 

Certifique-se de que o conteúdo do seu `platformio.ini` está configurado da seguinte forma:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino

; Velocidade do Monitor Serial e do Upload
monitor_speed = 115200
upload_speed = 115200

; Configuração de Flash obrigatória para ESP-WROOM-32 (NÃO usar Octal)
board_build.flash_mode = dio
board_build.f_flash = 40000000L

; Dependências de bibliotecas externas gerenciadas automaticamente
lib_deps =
    madhephaestus/ESP32Servo@^3.0.5

; Filtros do monitor serial (limpa caracteres de escape e adiciona timestamp)
monitor_filters = 
    direct
    esp32_exception_decoder
```

> ⚠️ **Por que `flash_mode = dio` e `upload_speed = 115200`?**
> A placa ESP-WROOM-32 (SoC ESP32-D0WD-V3) não possui suporte a barramentos Octal (8 vias), comuns apenas nos chips S3. O uso do modo DIO previne o erro de `invalid bootloader` em loop infinito. A velocidade conservadora de 115200 reduz interferências eletromagnéticas e ruídos em cabos USB longos na bancada.

---

## 🛠️ 3. Ajuste do Código em `src/main.cpp`

Como o projeto agora utiliza C++ padrão via PlatformIO (ao invés do preprocessamento implícito do `.ino` da Arduino IDE), o arquivo `src/main.cpp` deve conter obrigatoriamente a inclusão do núcleo Arduino no topo:

```cpp
#include <Arduino.h>
#include <ESP32Servo.h>

// Definição dos pinos e limites do pulso PWM
const int ESC_PIN = 13;       // GPIO conectado aos fios de sinal dos ESCs (GPIO 13 / Pino 15 na placa)
const int MIN_PULSE = 1000;   // 1000 us = Motor em repouso / 0%
const int MAX_PULSE = 2000;   // 2000 us = Rotação máxima (~14.000 RPM)

Servo esc;
int pulsoAtual = MIN_PULSE;

// Protótipos de funções auxiliares (boa prática em C++)
void ajustarPulso(int alvo);
void paradaEmergencia();
void exibirAjuda();

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==========================================");
  Serial.println("   VALIDAÇÃO MOTOR 1806 - BANCADA 233Hz   ");
  Serial.println("==========================================");

  // Aloca timers de hardware do ESP32 para geração de PWM a 50 Hz
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MIN_PULSE, MAX_PULSE);

  // Sequência de armamento obrigatória do ESC
  Serial.println("[STATUS] Armando o ESC com sinal neutro (1000 us)...");
  esc.writeMicroseconds(MIN_PULSE);

  Serial.println("[AVISO] Ligue a fonte regulada de 12V agora, se ainda nao ligou.");
  Serial.println("[STATUS] Aguardando os bipes de inicializacao dos drivers...");
  delay(3500);

  Serial.println("[OK] ESCs ARMADOS E PRONTOS PARA TESTE!");
  exibirAjuda();
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      ajustarPulso(pulsoAtual + 25);
    } 
    else if (c == '-' || c == '_') {
      ajustarPulso(pulsoAtual - 25);
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      paradaEmergencia();
    } 
    else if (isDigit(c)) {
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      
      if (valor >= 0 && valor <= 100) {
        int novoPulso = map(valor, 0, 100, MIN_PULSE, MAX_PULSE);
        ajustarPulso(novoPulso);
      } else if (valor >= 1000 && valor <= 2000) {
        ajustarPulso(valor);
      } else {
        Serial.println("[ERRO] Envie um valor entre 0 e 100.");
      }
    }
  }
}

void ajustarPulso(int alvo) {
  alvo = constrain(alvo, MIN_PULSE, MAX_PULSE);
  
  if (alvo > pulsoAtual) {
    for (int p = pulsoAtual; p <= alvo; p += 5) {
      esc.writeMicroseconds(p);
      delay(15);
    }
  } else {
    for (int p = pulsoAtual; p >= alvo; p -= 5) {
      esc.writeMicroseconds(p);
      delay(10);
    }
  }

  pulsoAtual = alvo;
  int pct = map(pulsoAtual, MIN_PULSE, MAX_PULSE, 0, 100);
  
  Serial.print(">> Pulso PWM: ");
  Serial.print(pulsoAtual);
  Serial.print(" us | Acelerador: ");
  Serial.print(pct);
  Serial.println(" %");
}

void paradaEmergencia() {
  esc.writeMicroseconds(MIN_PULSE);
  pulsoAtual = MIN_PULSE;
  Serial.println("\n[PARADA DE EMERGENCIA] Motores desligados imediatamente!");
}

void exibirAjuda() {
  Serial.println("------------------------------------------");
  Serial.println("COMANDOS DO MONITOR SERIAL:");
  Serial.println("  '+'       : Aumenta aceleracao em pequenos passos");
  Serial.println("  '-'       : Diminui aceleracao em pequenos passos");
  Serial.println("  '0 a 100' : Define % de aceleracao (ex: 25 e tecle Enter)");
  Serial.println("  's' / ESPACO : PARADA DE EMERGENCIA");
  Serial.println("------------------------------------------\n");
}
```

---

## ⚡ 4. Passo a Passo: Compilar, Gravar e Monitorar

No PlatformIO, todas as ações de ciclo de vida do firmware podem ser executadas pelos botões de atalho da **barra de status azul inferior** do VS Code ou pelo painel lateral do PlatformIO:

```text
 [✓ Build]   [→ Upload]   [🗑 Clean]   [🔌 Serial Monitor]
```

### 4.1 Compilação (`Build`)
1. Clique no ícone de visto (**`✓`**) na barra inferior (ou use o atalho `Ctrl + Alt + B`).
2. O PlatformIO compilará o código e as dependências (`ESP32Servo`).
3. Ao término, o terminal deverá exibir `[SUCCESS]` em verde.

### 4.2 Gravação (`Upload`)
1. Conecte a ESP32 à porta USB do computador usando um cabo de transferência de dados.
2. Certifique-se de que a porta serial não está aberta em outro programa.
3. Clique na seta horizontal apontando para a direita (**`→`**) na barra inferior (ou use `Ctrl + Alt + U`).
4. O PlatformIO detectará a porta COM automaticamente e enviará os binários.

> ⚠️ **Dica caso trave em `Connecting........_____.....`:**
> Se o console parar na tentativa de sincronismo serial, **mantenha pressionado o botão físico `BOOT` (IO0)** na placa por 2 segundos até surgir o progresso em percentual (`Writing at 0x00010000...`). Em seguida, solte-o.

### 4.3 Monitoramento Serial (`Serial Monitor`)
1. Clique no ícone de plugue/tomada (**`🔌`**) na barra inferior.
2. O terminal serial interno abrirá a **115200 baud**.
3. Pressione e solte o botão físico **`EN`** (Reset) na ESP32 para reiniciar a execução e acompanhar os logs de armamento.

---

## 💻 5. Comandos Úteis pelo Terminal Integrado do VS Code

Se preferir utilizar a linha de comando no terminal integrado (`Ctrl + ~`), execute na pasta do projeto:

| Ação | Comando PlatformIO CLI |
| :--- | :--- |
| **Compilar** | `pio run` |
| **Fazer Upload** | `pio run --target upload` |
| **Abrir Monitor Serial** | `pio device monitor` |
| **Upload + Monitor Automático** | `pio run --target upload && pio device monitor` |
| **Limpar Build Antigo** | `pio run --target clean` |
| **Listar Portas Conectadas** | `pio device list` |

---

## 🩺 6. Solução de Problemas Comuns no PlatformIO

* **Erro: `Could not open port COMx: PermissionError(13, 'Acesso negado')`:**
  * Outro processo está mantendo a porta presa. Feche o Monitor Serial anterior no VS Code (clicando no ícone de lixeira no canto do terminal) ou verifique se a Arduino IDE não ficou aberta em segundo plano.
* **Erro de compilação: `'LED_BUILTIN' was not declared in this scope`:**
  * O perfil genérico `esp32dev` não define o pino do LED interno. Utilize o número da porta física diretamente (para o LED onboard da ESP32 DevKit V1, utilize a **GPIO 2**).
* **Erro de inclusão ausente de bibliotecas:**
  * Não crie pastas manuais dentro de `.pio`. Todas as bibliotecas externas devem ser declaradas dentro da chave `lib_deps` no arquivo `platformio.ini` para que o gerenciador de pacotes cuide do download e versionamento.