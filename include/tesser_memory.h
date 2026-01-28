#ifndef TESSER_MEMORY_H
#define TESSER_MEMORY_H

#include <Arduino.h>

// Definição do Handle (não é um ponteiro, é um ID seguro)
typedef int16_t T_Handle;
#define NULL_HANDLE -1

// Inicializa as piscinas
void tesser_memory_init();

// Aloca um bloco de memória (Retorna um Handle, não um ponteiro)
T_Handle t_alloc_task_struct();

// Obtém o ponteiro real a partir do Handle (Só o Kernel pode fazer isso)
void* t_get_ptr(T_Handle handle);

#endif
