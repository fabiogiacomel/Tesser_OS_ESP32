#include <Arduino.h>
#include "tesser_hal.h"
#include "tesser_scheduler.h"
#include "tesser_tvm.h"
#include "tesser_web.h" // Inclui o Web
#include <LittleFS.h>

// --- MEMÓRIA DE SCRIPT (RAM) ---
// Agora é mutável! 512 bytes de espaço para programas.
uint8_t script_memory[512]; 

// Instância da VM
TVM_Context vm1;

// Tarefa que roda a VM
void task_run_vm() {
    for(int i=0; i<10; i++) {
        if (vm1.state == VM_WAITING || vm1.state == VM_STOPPED) {
            tvm_step(&vm1); 
            break; 
        }
        tvm_step(&vm1);
    }
}

// Tarefa de Física (Motor de Interpolação)
void task_physics_engine() {
    tesser_hal_update();
}

// --- PERSISTÊNCIA ---

// Adicione esta função auxiliar para carregar do disco
void load_saved_script() {
    if (LittleFS.exists("/autorun.txe")) {
        File f = LittleFS.open("/autorun.txe", "r");
        size_t len = f.size();
        
        if (len > sizeof(script_memory)) {
            Serial.println("[BOOT] Erro: Script salvo muito grande para RAM!");
            f.close();
            return;
        }
        
        f.read(script_memory, len);
        f.close();
        
        // Inicia VM
        tvm_init(&vm1, script_memory);
        Serial.printf("[BOOT] Script 'autorun.txe' carregado (%d bytes).\n", len);
    } else {
        Serial.println("[BOOT] Nenhum script salvo. Aguardando WiFi...");
    }
}

// --- FUNÇÃO DE RECARGA (Hot Reload & Save) ---
// Atualize a função de Upload para SALVAR antes de rodar
void load_new_script(uint8_t* data, size_t len) {
    if (len > sizeof(script_memory)) {
        Serial.println("[ERR] Script muito grande!");
        return;
    }

    Serial.println("[LOADER] Recebendo e Salvando...");
    
    // 1. Salva na Flash (Persistência)
    File f = LittleFS.open("/autorun.txe", "w");
    if (f) {
        f.write(data, len);
        f.close();
        Serial.println("[LOADER] Gravado em /autorun.txe");
    } else {
        Serial.println("[ERR] Falha ao salvar no LittleFS");
    }

    // 2. Carrega na RAM e Executa
    vm1.state = VM_STOPPED;
    memcpy(script_memory, data, len);
    tvm_init(&vm1, script_memory);
    
    Serial.printf("[LOADER] Novo script rodando. Tamanho: %d bytes\n", len);
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n=== TESSER OS v1.0 (GOLD MASTER) ===");

    tesser_hal_init();
    
    // REGISTRO DE SENSORES
    // Botão BOOT do ESP32 (GPIO 0)
    // ID 3 (0=LED, 1=SERVO, 2=SERVO)
    tesser_register_mui("BTN_BOOT", MUI_TYPE_GPIO_IN, 0, 0, 1);

    tesser_scheduler_init();
    
    // INICIALIZAÇÃO CRÍTICA DO FILESYSTEM
    // Precisamos iniciar o LittleFS aqui para ler o script de boot
    if(!LittleFS.begin()){
        Serial.println("[FS] Formatando LittleFS (Primeiro uso)...");
        LittleFS.format();
        LittleFS.begin();
    }
    
    // INICIALIZA O WEB STUDIO
    tesser_web_init(); 

    // TENTA CARREGAR SCRIPT SALVO (Não carrega mais o default_script da RAM)
    load_saved_script();

    Serial.println("--- Criando Tarefas ---");
    
    // PRIORIDADE MÁXIMA (20ms = 50Hz)
    // Essencial para o movimento ser fluído
    tesser_create_task("PHYSICS", task_physics_engine, 20);

    tesser_create_task("VM_CORE", task_run_vm, 10);
}

void loop() {
    tesser_schedule();
}
