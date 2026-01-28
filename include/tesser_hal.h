#ifndef TESSER_HAL_H
#define TESSER_HAL_H

#include "tesser_types.h"

// Variáveis Globais do Kernel (Externas)
extern MUI mui_registry[MAX_MUIS];
extern uint16_t mui_count;

// Funções do HAL
void tesser_hal_init();
void tesser_identify_cpu();
void tesser_register_mui(const char* name, MuiType type, uint8_t addr, uint16_t p_min, uint16_t p_max);
void tesser_set_mui(uint16_t id, uint16_t value); // A função mágica de abstração
int16_t tesser_get_mui(uint16_t id); // Leitura do mundo

// --- FÍSICA ---
void tesser_hal_update(); // A função de física (Tick)
void tesser_set_mui_smooth(uint16_t id, uint16_t target, uint16_t time_ms);

#endif
