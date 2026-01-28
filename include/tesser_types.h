#ifndef TESSER_TYPES_H
#define TESSER_TYPES_H

#include <Arduino.h> // Traz tipos como uint8_t, uint16_t

// Configurações do Kernel
#define MAX_MUIS 64        // Limite de órgãos
#define MUI_VAL_MIN 0
#define MUI_VAL_MAX 1000

// Tipos de Hardware (A "Personalidade" do MUI)
typedef enum {
    MUI_TYPE_GPIO_OUT = 0, // LED, Relé
    MUI_TYPE_SERVO_PCA = 1, // Servo ligado no PCA9685
    MUI_TYPE_GPIO_IN = 2,  // Novo: Botão ou Sensor Digital
    MUI_TYPE_ANALOG_IN = 3 // Novo: Potenciômetro ou LDR
} MuiType;

// O Átomo do Robô (Menor Unidade Indivisível)
typedef struct {
    uint16_t id;
    char name[12];
    
    MuiType type;          // Quem sou eu?
    uint8_t address;       // GPIO Pin ou Canal do PCA (0-15)
    
    // --- ESTADO FÍSICO ---
    uint16_t value;        // O valor atual (Inteiro, para o mundo externo)
    
    // --- MOTOR DE FÍSICA (Novo) ---
    float current_f;       // Valor flutuante interno (para precisão decimal)
    uint16_t target;       // Onde queremos chegar?
    float step_per_tick;   // Quanto andar a cada 20ms?
    bool moving;           // Estamos em movimento?

    // Calibração
    uint16_t phys_min;     
    uint16_t phys_max;

    bool active;           // Está funcionando?
} MUI;

#endif
