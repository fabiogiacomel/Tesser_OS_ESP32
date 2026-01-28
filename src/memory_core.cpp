#include "tesser_memory.h"

// Configuração da Piscina de Tarefas
#define MAX_TASKS 10
#define TASK_STRUCT_SIZE 32 // Tamanho arbitrário por enquanto

// A Memória Física (Estática, reservada na compilação)
uint8_t task_pool[MAX_TASKS][TASK_STRUCT_SIZE];
bool task_slot_used[MAX_TASKS];

void tesser_memory_init() {
    Serial.println("[MEM] Inicializando Piscinas de Memória...");
    for(int i=0; i<MAX_TASKS; i++) task_slot_used[i] = false;
}

T_Handle t_alloc_task_struct() {
    for(int i=0; i<MAX_TASKS; i++) {
        if (!task_slot_used[i]) {
            task_slot_used[i] = true;
            // Limpa a memória
            memset(task_pool[i], 0, TASK_STRUCT_SIZE);
            return (T_Handle)i; // O Handle é apenas o índice!
        }
    }
    Serial.println("[ERR] Out of Memory (Task Pool)");
    return NULL_HANDLE;
}

void* t_get_ptr(T_Handle handle) {
    if (handle < 0 || handle >= MAX_TASKS) return NULL;
    return (void*)task_pool[handle];
}
