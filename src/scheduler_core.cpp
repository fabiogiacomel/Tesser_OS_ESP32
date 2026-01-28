#include "tesser_scheduler.h"

// Lista de Handles das tarefas ativas
T_Handle active_tasks[10];
uint8_t task_count = 0;

void tesser_scheduler_init() {
    Serial.println("[SCHED] Inicializando Maestro...");
    tesser_memory_init(); // O Scheduler precisa de memória
    task_count = 0;
}

void tesser_create_task(const char* name, TaskFunction code, uint32_t interval) {
    // 1. Pede memória ao Gerenciador
    T_Handle h = t_alloc_task_struct();
    
    if (h != NULL_HANDLE) {
        // 2. Converte Handle para Ponteiro para configurar
        TCB* new_task = (TCB*)t_get_ptr(h);
        
        // 3. Configura a Tarefa
        new_task->pid = task_count;
        strncpy(new_task->name, name, 9);
        new_task->code = code;
        new_task->interval = interval;
        new_task->last_run = 0;
        new_task->enabled = true;
        
        // 4. Registra na lista de execução
        active_tasks[task_count] = h;
        task_count++;
        
        Serial.printf("[SCHED] Tarefa Criada: %s (PID %d) @ %dms\n", name, new_task->pid, interval);
    }
}

// O Coração do Multitarefa (Cooperative Tick Scheduler)
void tesser_schedule() {
    uint32_t now = millis();
    
    for (int i = 0; i < task_count; i++) {
        T_Handle h = active_tasks[i];
        TCB* task = (TCB*)t_get_ptr(h);
        
        if (task->enabled) {
            // Verifica se está na hora de rodar
            if (now - task->last_run >= task->interval) {
                // Executa a tarefa!
                task->code();
                
                // Atualiza o relógio da tarefa
                task->last_run = now;
            }
        }
    }
}
