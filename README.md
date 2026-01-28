# Tesser OS (v1.0 Gold Master)

**Sistema Operacional de Robótica com Abstração de Hardware e Máquina Virtual**

> "A alma do robô não deve depender do corpo que ela habita."

O **Tesser OS** é um Kernel RTOS (Real-Time Operating System) projetado para microcontroladores (ESP32), focado em separar a lógica de comportamento (Software) da implementação física (Hardware). Ele utiliza uma Máquina Virtual baseada em pilha (TVM) para executar scripts dinâmicos, permitindo atualizações de comportamento via WiFi sem necessidade de recompilar o firmware.

---

## 🏗️ Arquitetura do Sistema

O Tesser é construído em camadas para garantir estabilidade e plasticidade:

1. **HAL (Hardware Abstraction Layer):** Converte componentes físicos (LEDs, Servos PCA9685, Botões) em **MUIs** (Menor Unidade Indivisível). O sistema vê tudo como IDs (0 a 64) com valores normalizados (0-1000).
2. **Physics Engine (50Hz):** Uma tarefa de alta prioridade que interpola movimentos. O Kernel não "teletransporta" servos; ele calcula trajetórias suaves automaticamente.
3. **TVM (Tesser Virtual Machine):** Um processador virtual que executa bytecode. Ele é isolado, seguro e multitarefa.
4. **Scheduler Cooperativo:** Gerencia o tempo da CPU entre a Física, a VM e o Servidor Web.
5. **Web Studio:** IDE embarcada hospedada no próprio robô para desenvolvimento e deploy OTA (Over-The-Air).

---

## 🔌 Mapeamento de Hardware (MUI Map)

Na versão v1.0, o HAL inicializa os seguintes órgãos automaticamente:

| ID (MUI) | Nome Interno | Tipo | Conexão Física | Descrição |
| --- | --- | --- | --- | --- |
| **0** | `SYS_LED` | GPIO Out | Pino 2 (Builtin) | LED de Status |
| **1** | `SERVO_BASE` | Servo (PCA) | PCA9685 Canal 0 | Servo da Base |
| **2** | `SERVO_OMBRO` | Servo (PCA) | PCA9685 Canal 1 | Servo do Ombro |
| **3** | `BTN_BOOT` | GPIO In | Pino 0 (Boot) | Botão da Placa (Input) |

> **Nota:** Valores são sempre normalizados de **0 a 1000**.
> * **Servos:** 0 = 0°, 1000 = 180° (Mapeado internamente para pulsos PWM).
> * **Botões:** 0 = Solto, 1000 = Pressionado.
> 
> 

---

## 📜 Linguagem T-ASM (Reference Manual)

A **Tesser Assembly** é a linguagem utilizada para programar a TVM. O compilador JS embutido na IDE converte estas instruções para Bytecode.

### Estrutura Básica

* **Comentários:** Iniciados por `;`.
* **Labels:** Palavras terminadas em `:` (ex: `START:`) definem pontos de salto.
* **Argumentos:** Números inteiros. Tempos em milissegundos.

### Tabela de Opcodes

| Opcode | Instrução | Argumentos | Stack (Antes -> Depois) | Descrição |
| --- | --- | --- | --- | --- |
| `0x01` | **PUSH** | `[valor]` | `[] -> [val]` | Empilha um número (int16). |
| `0x02` | **MUI_SET** | `[id]` | `[val] -> []` | Envia o valor do topo para o órgão `id`. (Movimento imediato). |
| `0x03` | **WAIT** | - | `[ms] -> []` | Pausa a VM por `ms` milissegundos. O Kernel continua rodando. |
| `0x04` | **JMP** | `[label]` | - | Salta incondicionalmente para a Label ou Offset. |
| `0x05` | **SMOOTH** | `[id]` | `[val, ms] -> []` | Move o órgão `id` para o valor `val` em `ms` tempo (Interpolação). |
| `0x06` | **MUI_GET** | `[id]` | `[] -> [val]` | Lê o sensor `id` e empilha o resultado (0 ou 1000). |
| `0x07` | **SUB** | - | `[A, B] -> [A-B]` | Subtrai os dois valores do topo. |
| `0x08` | **JMP_POS** | `[label]` | `[val] -> []` | Salta para Label SE `val > 0`. |

---

## 💻 Exemplo de Código (The Sentinel)

Este script demonstra leitura de sensor, lógica condicional, labels e movimento suave.

```asm
; Script: Sentinela v1
; Comportamento: Patrulha suavemente. Se botão apertado, ataque rápido.

START:
    ; --- LEITURA DE SENSOR ---
    MUI_GET 3        ; Lê Botão BOOT (MUI 3)
    PUSH 500         ; Limiar de decisão
    SUB              ; Pilha = (ValorBotao - 500)
    JMP_POS :ATAQUE  ; Se resultado > 0, vai para ATAQUE

    ; --- MODO PATRULHA (Calmo) ---
    PUSH 0           ; Posição 0
    PUSH 1000        ; Tempo: 1 segundo
    SMOOTH 1         ; Move Servo Base
    
    PUSH 1000        ; Espera o movimento acabar
    WAIT
    
    PUSH 1000        ; Posição 1000
    PUSH 1000        ; Tempo: 1 segundo
    SMOOTH 1
    
    PUSH 1000
    WAIT
    
    JMP :START       ; Loop Infinito

ATAQUE:
    ; --- MODO REAÇÃO (Agressivo) ---
    PUSH 500         ; Vai para o meio
    PUSH 100         ; Muito rápido (100ms)
    SMOOTH 1
    
    ; Pisca LED de Alerta
    PUSH 1000
    MUI_SET 0        ; Liga LED
    PUSH 200
    WAIT
    PUSH 0
    MUI_SET 0        ; Desliga LED
    
    PUSH 500         ; Pequena pausa tática
    WAIT
    
    JMP :START       ; Retorna à vigilância

```

---

## 🚀 Guia de Instalação e Deploy

### Requisitos

* **Hardware:** ESP32 DevKit V1 + Placa PCA9685 (I2C) + Servos.
* **Software:** VS Code + Extensão PlatformIO.

### Passo a Passo

1. **Conexões Físicas:**
* PCA9685 SDA -> ESP32 GPIO 21
* PCA9685 SCL -> ESP32 GPIO 22
* PCA9685 VCC/GND -> Fonte Externa 5V (Não alimente servos pelo USB!)


2. **Flash do Sistema de Arquivos (IDE):**
* No PlatformIO, vá em `Project Tasks` -> `Platform`.
* Execute **Build Filesystem Image**.
* Execute **Upload Filesystem Image**.
* *Isso grava o `index.html` e o compilador no ESP32.*


3. **Flash do Firmware (Kernel):**
* Execute **Upload** (Seta p/ direita na barra inferior).


4. **Uso:**
* Conecte-se ao WiFi: `Tesser_Robot` (Senha: `tesser_control`).
* Acesse `http://192.168.4.1`.
* Programe, Compile e envie o Upload.
* *O script é salvo automaticamente na Flash e rodará sozinho no próximo boot.*



---

## 🛠️ Solução de Problemas

* **O Robô não mexe:** Verifique se há script carregado (o Boot Log na Serial diz "Script loaded"). Verifique a alimentação externa dos servos.
* **Erro "PCA9685 não encontrado":** Verifique a fiação I2C (SDA/SCL). O Kernel entra em modo simulação se não achar a placa.
* **Script falha ao compilar:** Verifique se as Labels têm `:`. Verifique se os Opcodes estão em maiúsculo.

---

**Desenvolvido por Fábio Giacomel**
*Projeto Tesser - Jan/2026*
