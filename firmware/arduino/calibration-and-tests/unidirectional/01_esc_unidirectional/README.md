# 🎮 Firmware de Controle da Bancada Vibratória (0–233 Hz)

Documentação técnica do firmware para acionamento e controle dos motores brushless (BLDC) da bancada de qualificação estrutural para nanossatélites da equipe **Ad Astra (IFSC / OBSAT)**.

---

## 📌 Visão Geral do Firmware

* **Arquivo principal:** `01_esc_unidirectional.ino`
* **Tipo de Controle:** ESC Unidirecional (Padrão Aero / SimonK / BLHeli convencional)
* **Microcontrolador Alvo:** ESP32-WROOM-32 (ESP32 DevKit V1)
* **Frequência de Pulso ESC:** 50 Hz (período de 20 ms)
* **Faixa de Trabalho do Pulso:** 1000 µs (0% / parado) a 2000 µs (100% / ~14.000 RPM a 233 Hz)
* **Pino de Saída PWM:** GPIO 18 (ligado em paralelo ao sinal dos dois ESCs)
* **Taxa de Comunicação Serial:** 115200 baud


---

## 💻 1. Configuração do Ambiente na Arduino IDE

### 1.1 Instalação do Pacote de Placas ESP32
1. Na Arduino IDE, acesse **Arquivo > Preferências** (ou `Ctrl + ,`).
2. No campo **URLs do Gerenciador de Placas Adicionais**, insira o endereço oficial da Espressif:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
   *(Se já existirem outras URLs, separe-as por vírgula ou cole em uma nova linha no painel lateral).*
3. Clique em **OK**.
4. Acesse o menu lateral **Gerenciador de Placas** (ícone de placa ou `Ctrl + Shift + B`), digite `esp32` (desenvolvido pela *Espressif Systems*) e clique em **Instalar**.

---

### 1.2 Instalação da Biblioteca Obrigatória
O firmware utiliza a biblioteca **ESP32Servo** para manipulação precisa dos timers de hardware e compatibilidade com drivers ESC:
1. Acesse o menu lateral **Gerenciador de Bibliotecas** (ou `Ctrl + Shift + I`).
2. Pesquise por `ESP32Servo` (de *Kevin Harrington*).
3. Clique em **Instalar**.

---

## 🔌 2. Reconhecimento da Porta Serial e Instalação de Drivers

Se a placa for plugada na USB e o menu **Ferramentas > Porta** estiver desabilitado (em cinza), o computador não reconheceu o chip conversor USB-Serial.

### 2.1 Identificação do Chip da Placa
Observe a serigrafia do pequeno chip integrado ao lado da porta USB da placa:
* **Chip Quadrado Menor:** **Silicon Labs CP2102** (padrão na maioria dos módulos DOIT DevKit V1).
* **Chip Retangular Comprido:** **WCH CH340 / CH341** (comum em réplicas NodeMCU-32S).

### 2.2 Procedimento de Instalação no Windows

#### Para placas com chip CP2102:
1. Baixe o pacote **CP210x Universal Windows Driver** no site oficial da Silicon Labs.
2. Extraia completamente o arquivo `.zip` para uma pasta comum (*não tente instalar de dentro do zip*).
3. Localize o arquivo `silabser.inf` (ícone de papel com engrenagem, tipo *Informações de Instalação*).
4. Clique com o botão direito sobre `silabser.inf` e selecione **Instalar** (no Windows 11, clique antes em *Mostrar mais opções*).
5. Confirme a permissão de administrador. O Windows informará: *"A operação foi concluída com êxito"*.

#### Para placas com chip CH340:
1. Baixe e execute o instalador executável oficial `CH341SER.EXE`.
2. Clique no botão **INSTALL** e aguarde a notificação de confirmação (*Driver pre-installed successfully*).

### 2.3 Como Confirmar a Porta COM Atribuída
1. Pressione `Windows + X` e abra o **Gerenciador de Dispositivos**.
2. Expanda a categoria **Portas (COM e LPT)**.
3. A placa deve aparecer identificada como:
   * `Silicon Labs CP210x USB to UART Bridge (COMx)` ou
   * `USB-SERIAL CH340 (COMx)`.
4. Retorne à Arduino IDE: a porta `COMx` estará disponível em **Ferramentas > Porta**.

> 💡 **Dica de Bancada:** Certifique-se de que o cabo USB utilizado é um **cabo de dados**. Cabos de carregamento de bancada que possuem apenas fios de alimentação (sem as linhas de dados $D+$ e $D-$) não geram porta COM no sistema operacional.

---

## ⚙️ 3. Parâmetros Críticos de Gravação (Aba Ferramentas)

A seleção inadequada de opções de barramento de memória impede a gravação ou corrompe a inicialização do chip. Configure as opções em **Ferramentas** exatamente assim:

| Parâmetro na Arduino IDE | Valor Obrigatório | Observação / Justificativa |
| :--- | :--- | :--- |
| **Placa** | `ESP32 Dev Module` | Perfil padrão para SoCs ESP-WROOM-32 |
| **Flash Mode** | **`DIO`** | **CRÍTICO:** O ESP-WROOM-32 **não suporta Octal**. Usar Octal causa reinicialização infinita |
| **Flash Frequency** | `80MHz` (ou `40MHz`) | 40 MHz oferece maior estabilidade contra ruídos de cabo |
| **Flash Size** | `4MB (32Mb)` | Tamanho nominal do chip SPI embutido |
| **Partition Scheme** | `Default 4MB with spiffs` | Alocação balanceada padrão |
| **PSRAM** | `Disabled` | Módulos padrão WROOM-32 não possuem chip de PSRAM externa |
| **Upload Speed** | `115200` ou `921600` | Reduza para **`115200`** se o upload falhar por ruído |

---

## 🩺 4. Diagnóstico de Inicialização e Hardware (Troubleshooting)

### 4.1 Validação do Bootlog via Monitor Serial
Para verificar a saúde do microcontrolador sem carregar códigos complexos:
1. Abra o **Monitor Serial** na Arduino IDE (`Ctrl + Shift + M`).
2. Ajuste a velocidade para **115200 baud**.
3. Pressione e solte o botão físico **EN** (ou **RST**) na placa.
4. O chip deverá responder imediatamente com os registros da ROM:
   ```text
   rst:0x1 (POWERON_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)
   configsip: 0, SPIWP:0xee
   clk_drv:0x00,q_drv:0x00,d_drv:0x00,cs0_drv:0x00,hd_drv:0x00,wp_drv:0x00
   mode:DIO, clock div:2
   ...
   ```

### 4.2 Falhas Conhecidas e Soluções de Bancada

* **Placa travada em `Connecting........_____.....` durante o upload:**
  * No momento em que essa mensagem surgir na barra inferior da Arduino IDE, **mantenha pressionado o botão BOOT (IO0)** na ESP32 por 2 segundos até o progresso em percentual começar a avançar. Em seguida, solte-o.
* **Aviso `Failed to communicate with the flash chip`:**
  * Indica conflito de strapping pin no barramento SPI ou falha de tensão. Verifique o pino **P12 (GPIO 12)**: se houver circuitos externos ligados a ele com nível lógico alto (3,3 V) no momento do boot, a ESP32 rebaixa a alimentação da flash interna para 1,8 V, fazendo o chip desaparecer. Mantenha os pinos de strapping livres durante a gravação.
* **Diagnóstico de Flash Queimada via Terminal:**
  * Se o comando `esptool.py flash_id` acusar `Manufacturer: 00` e `Device: 0000` repetidamente com a tensão correta, o chip flash SPI interno da placa sofreu dano físico por curto ou estática e a unidade deve ser descartada.

---

## ⚡ 5. Esquema de Montagem Elétrica do Ensaio

```text
 [ Fonte de Bancada 12V ]
    (+) Vermelho ───────────► Fios GROSSOS Vermelhos do ESC 1 e ESC 2
    (-) Preto    ───────────► Fios GROSSOS Pretos do ESC 1 e ESC 2  ════► [ Pino GND da ESP32 ]
                                   │
                                   ▼
 [ ESP32-WROOM ]             [ ESCs 1 e 2 ] ═══════════ (3 Fases) ════► [ 2x Motores BLDC ]
    GND          ───────────► Fios FINOS Pretos/Marrons (GND)
    GPIO 18      ───────────► Fios FINOS Brancos/Amarelos (Sinal PWM em paralelo)
   (NÃO LIGAR)                Fio FINO Vermelho do ESC 2 ─────────────► [ISOLADO COM FITA]
```

### Regras Obrigatórias de Segurança de Circuito:
1. **GND Comum:** O terminal (-) da fonte de 12 V deve estar ligado ao GND da ESP32 para garantir o mesmo nível de referência lógico.
2. **Proteção contra Conflito de Reguladores BEC (5 V):**
   * Ao programar com a ESP32 plugada na porta USB do computador, **isole os fios finos vermelhos de ambos os ESCs**.
   * Em operação autônoma sem USB, utilize apenas **um** fio fino vermelho do ESC 1 no pino `VIN` da ESP32. O fio fino vermelho do ESC 2 deve ser **sempre isolado** para evitar circulação de corrente reversa entre reguladores.
3. **Contra-Rotação dos Motores:** Para que o Motor 2 gire em sentido contrário ao Motor 1 (anulando esforços laterais $F_x$), inverta a conexão de **duas das três fases** entre o ESC 2 e o motor. Nunca inverta os fios da fonte de alimentação de 12 V.

---

## 🚀 6. Guia de Operação do Firmware

1. Conecte a ESP32 à USB e abra a porta COM correta.
2. Realize o upload do código `controle_bancada.ino`.
3. Abra o **Monitor Serial** ajustado para **115200 baud**.
4. Ligue a fonte regulada de 12 V na bancada (com limite preventivo em 3 A a 5 A).
5. O firmware executará a **rotina de armamento de segurança** mantendo 1000 µs durante 3,5 segundos. Os ESCs emitirão os bipes característicos de confirmação (3 bipes curtos + 1 bipe longo).
6. **Comandos Interativos via Serial:**
   * `+` : Incrementa suavemente a aceleração (+2,5%).
   * `-` : Decrementa suavemente a aceleração (-2,5%).
   * `0` a `100` : Aplica diretamente a porcentagem de acelerador através de uma rampa linear de proteção (ex.: digite `20` e tecle Enter).
   * `s` ou `Barra de Espaço` : **PARADA DE EMERGÊNCIA (E-STOP)** imediata, forçando o sinal dos motores para 1000 µs (0%).