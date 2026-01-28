#ifndef TESSER_TVM_H
#define TESSER_TVM_H

#include <Arduino.h>
#include "tesser_hal.h"

// Configurações da VM
#define TVM_STACK_SIZE 16

// Estados da VM
typedef enum {
    VM_STOPPED,
    VM_RUNNING,
    VM_WAITING // Dormindo (WAIT opcode)
} VMState;

// O Contexto (O "Save Game" da VM)
typedef struct {
    const uint8_t* bytecode; // Ponteiro para o código (Read-Only)
    uint16_t pc;             // Program Counter (Onde estou lendo?)
    
    int16_t stack[TVM_STACK_SIZE]; // Pilha de Dados
    uint8_t sp;                    // Stack Pointer
    
    VMState state;
    uint32_t wait_until;     // Para o opcode WAIT
} TVM_Context;

// Lista de Opcodes (A Linguagem de Máquina)
enum Opcode {
    OP_EXIT     = 0x00,
    OP_PUSH     = 0x01, // PUSH [val_16bit]
    OP_MUI_SET  = 0x02, // MUI_SET [mui_id_8bit] (Pop value)
    OP_WAIT     = 0x03, // WAIT (Pop ms)
    OP_JMP_REL  = 0x04, // JMP [offset_signed_16bit]
    OP_SMOOTH   = 0x05, // SMOOTH [mui_id] (Pop Target, Pop Time)
    // --- LÓGICA & INPUT ---
    OP_MUI_GET  = 0x06, // MUI_GET [mui_id] (Push Value)
    OP_SUB      = 0x07, // SUB (Pop A, Pop B -> Push A-B)
    OP_JMP_POS  = 0x08  // JMP_IF_POS [offset] (Pop Cond, if > 0 Jump)
};

// Funções
void tvm_init(TVM_Context* ctx, const uint8_t* code);
void tvm_step(TVM_Context* ctx); // Executa um ciclo

#endif
