#include "tesser_hal.h"
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// Instância do Driver (Endereço padrão 0x40)
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
bool has_pca = false;

// Instanciação da Memória Global
MUI mui_registry[MAX_MUIS];
uint16_t mui_count = 0;

void tesser_identify_cpu() {
    Serial.print("[KERNEL] CPU Detectada: ");
    #ifdef TESSER_ARCH_ESP32
        Serial.println("ESP32 (Xtensa Dual-Core) @ 240MHz");
    #else
        Serial.println("GENERIC / UNKNOWN");
    #endif
}

void tesser_register_mui(const char* name, MuiType type, uint8_t addr, uint16_t p_min, uint16_t p_max) {
    if (mui_count >= MAX_MUIS) {
        Serial.println("[ERR] Falha ao registrar MUI: Memória Cheia");
        return;
    }

    MUI* m = &mui_registry[mui_count]; // Ponteiro para o slot livre
    
    m->id = mui_count;
    strncpy(m->name, name, 11);
    m->type = type;
    m->address = addr;
    m->phys_min = p_min;
    m->phys_max = p_max;
    m->value = 0;
    m->active = true;
    
    // Inicializa Física
    m->current_f = 0.0;
    m->target = 0;
    m->step_per_tick = 0.0;
    m->moving = false;

    // Configuração Física Real
    if (type == MUI_TYPE_GPIO_OUT) {
        pinMode(addr, OUTPUT);
    }
    else if (type == MUI_TYPE_GPIO_IN) {
        pinMode(addr, INPUT_PULLUP); // Padrão seguro para botões
    }
    // PCA não precisa de config por canal

    Serial.printf("[HAL] MUI #%d Registrado: %s (Tipo %d, Addr %d)\n", m->id, name, type, addr);
    mui_count++;
}

// A FUNÇÃO DE TRADUÇÃO (Plasticidade)
// Transforma Valor Normalizado (0-1000) em Física (HIGH/LOW/PWM)
void tesser_set_mui(uint16_t id, uint16_t value) {
    if (id >= mui_count) return; // Proteção

    MUI* m = &mui_registry[id];
    
    // Clamp de segurança
    if (value > 1000) value = 1000;
    m->value = value; // Atualiza a "memória" do Kernel

    if (m->type == MUI_TYPE_GPIO_OUT) {
        // Lógica simples: >500 é ligado, <500 é desligado
        digitalWrite(m->address, (value > 500) ? HIGH : LOW);
    }
    else if (m->type == MUI_TYPE_SERVO_PCA && has_pca) {
        // Lógica de Servo (A Grande Abstração)
        // O Tesser recebe 0-1000 (Abstrato)
        // O HAL converte para 150-600 (Físico Real)
        uint16_t pulse = map(value, 0, 1000, m->phys_min, m->phys_max);
        pwm.setPWM(m->address, 0, pulse);
    }
}

// NOVA FUNÇÃO: Leitura do Mundo
int16_t tesser_get_mui(uint16_t id) {
    if (id >= mui_count) return 0;
    MUI* m = &mui_registry[id];
    
    // Atualiza o valor interno
    if (m->type == MUI_TYPE_GPIO_IN) {
        // Inverte lógica (Pullup: LOW = Apertado = 1000)
        m->value = (digitalRead(m->address) == LOW) ? 1000 : 0;
    }
    else if (m->type == MUI_TYPE_ANALOG_IN) {
        // ESP32 ADC (0-4095) -> Normalizado (0-1000)
        int raw = analogRead(m->address);
        m->value = map(raw, 0, 4095, 0, 1000);
    }
    
    return m->value;
}

// NOVA FUNÇÃO: Define um movimento suave
void tesser_set_mui_smooth(uint16_t id, uint16_t target, uint16_t time_ms) {
    if (id >= mui_count) return;
    MUI* m = &mui_registry[id];

    // Se o tempo for 0, usa o movimento instantâneo antigo
    if (time_ms == 0) {
        tesser_set_mui(id, target);
        m->moving = false;
        m->current_f = (float)target; // Sincroniza
        return;
    }

    // Limites
    if (target > 1000) target = 1000;

    // Cálculo da Trajetória
    // Physics Tick = 20ms. Quantos ticks cabem no tempo total?
    float total_ticks = (float)time_ms / 20.0;
    if (total_ticks < 1.0) total_ticks = 1.0;

    float delta = (float)target - m->current_f;
    
    m->target = target;
    m->step_per_tick = delta / total_ticks;
    m->moving = true;
}

// O PHYSICS LOOP (Deve rodar a cada 20ms)
void tesser_hal_update() {
    for(int i=0; i<mui_count; i++) {
        MUI* m = &mui_registry[i];
        
        if (m->moving) {
            // Aplica o passo
            m->current_f += m->step_per_tick;

            // Verificação de Chegada (Sem overshoot)
            bool finished = false;
            if (m->step_per_tick > 0 && m->current_f >= m->target) finished = true;
            if (m->step_per_tick < 0 && m->current_f <= m->target) finished = true;

            if (finished) {
                m->current_f = (float)m->target;
                m->moving = false;
            }

            // Converte para inteiro e atualiza o hardware
            // Chamamos a função antiga para fazer o trabalho sujo (I2C/GPIO)
            tesser_set_mui(i, (uint16_t)m->current_f);
        }
    }
}

void tesser_hal_init() {
    Serial.println("[HAL] Iniciando Camada de Abstração...");
    
    // 1. LED Builtin (MUI 0) - GPIO
    tesser_register_mui("SYS_LED", MUI_TYPE_GPIO_OUT, 2, 0, 1);

    // 2. Tenta iniciar o PCA9685 (I2C)
    // ESP32 Padrão: SDA=21, SCL=22
    Wire.begin();

    // Teste simples de "Ping" no I2C
    Wire.beginTransmission(0x40);
    if (Wire.endTransmission() == 0) {
        Serial.println("[HAL] Placa PCA9685 Detectada!");
        pwm.begin();
        pwm.setOscillatorFrequency(27000000);
        pwm.setPWMFreq(50); // 50Hz é padrão para servos analógicos
        has_pca = true;

        // REGISTRA OS SERVOS (Manifesto Somático)
        // Vamos registrar o Canal 0 do PCA como "SERVO_BASE"
        // Pulsos típicos: 150 (0 graus) a 600 (180 graus)
        tesser_register_mui("SERVO_BASE", MUI_TYPE_SERVO_PCA, 0, 150, 600);
        tesser_register_mui("SERVO_OMBRO", MUI_TYPE_SERVO_PCA, 1, 150, 600);
    } else {
        Serial.println("[HAL] PCA9685 NÃO encontrado. Modo simulação.");
    }
}
