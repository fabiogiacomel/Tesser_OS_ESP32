#ifndef TESSER_SCHEDULER_H
#define TESSER_SCHEDULER_H

#include "tesser_memory.h"

// Tipo de função para tarefas (ponteiro de função)
typedef void (*TaskFunction)();

// A Estrutura de Controle de Tarefa (TCB)
typedef struct {
    uint16_t pid;
    char name[10];
    TaskFunction code;      // O código a executar
    uint32_t interval;      // A cada quantos ms roda?
    uint32_t last_run;      // Quando rodou pela última vez?
    bool enabled;
} TCB;

void tesser_scheduler_init();

// Cria uma tarefa nova
void tesser_create_task(const char* name, TaskFunction code, uint32_t interval);

// A função que deve ser chamada no loop() do Arduino
void tesser_schedule();

#endif
