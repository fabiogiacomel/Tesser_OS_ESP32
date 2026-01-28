#include "tesser_tvm.h"

// Helpers para ler bytes do array de código
uint8_t fetch_byte(TVM_Context* ctx) {
    return ctx->bytecode[ctx->pc++];
}

int16_t fetch_int16(TVM_Context* ctx) {
    uint8_t high = fetch_byte(ctx);
    uint8_t low = fetch_byte(ctx);
    return (int16_t)((high << 8) | low);
}

void tvm_init(TVM_Context* ctx, const uint8_t* code) {
    ctx->bytecode = code;
    ctx->pc = 0;
    ctx->sp = 0;
    ctx->state = VM_RUNNING;
    ctx->wait_until = 0;
    Serial.println("[TVM] Máquina Virtual Iniciada.");
}

void tvm_step(TVM_Context* ctx) {
    // 1. Verifica se está dormindo (WAIT)
    if (ctx->state == VM_WAITING) {
        if (millis() >= ctx->wait_until) {
            ctx->state = VM_RUNNING; // Acorda!
        } else {
            return; // Continua dormindo, cede a vez
        }
    }

    if (ctx->state != VM_RUNNING) return;

    // 2. Fetch (Busca Instrução)
    uint8_t opcode = fetch_byte(ctx);

    // 3. Decode & Execute
    switch (opcode) {
        case OP_EXIT:
            ctx->state = VM_STOPPED;
            Serial.println("[TVM] Script finalizado.");
            break;

        case OP_PUSH: { // PUSH [valor]
            int16_t val = fetch_int16(ctx);
            if (ctx->sp < TVM_STACK_SIZE) {
                ctx->stack[ctx->sp++] = val;
            }
            break;
        }

        case OP_MUI_SET: { // MUI_SET [id] -> Usa valor da pilha
            uint8_t mui_id = fetch_byte(ctx);
            if (ctx->sp > 0) {
                int16_t val = ctx->stack[--ctx->sp]; // Pop
                tesser_set_mui(mui_id, val);         // Chama o Kernel
            }
            break;
        }

        case OP_WAIT: { // WAIT -> Usa valor da pilha (ms)
            if (ctx->sp > 0) {
                int16_t ms = ctx->stack[--ctx->sp];
                ctx->wait_until = millis() + ms;
                ctx->state = VM_WAITING; // Pausa a VM
            }
            break;
        }

        case OP_JMP_REL: { // JMP [offset] -> Loop
            int16_t offset = fetch_int16(ctx);
            ctx->pc += offset; // Pula para trás ou frente
            break;
        }

        case OP_SMOOTH: { // SMOOTH [id]
            uint8_t mui_id = fetch_byte(ctx);
            if (ctx->sp >= 2) {
                int16_t time_ms = ctx->stack[--ctx->sp]; // Topo: Tempo
                int16_t target = ctx->stack[--ctx->sp];  // Fundo: Alvo
                
                // Chama a nova função do HAL
                tesser_set_mui_smooth(mui_id, target, time_ms);
            }
            break;
        }

        case OP_MUI_GET: { // GET [id] -> Push Valor
            uint8_t mui_id = fetch_byte(ctx);
            int16_t val = tesser_get_mui(mui_id); // Lê do HAL
            if (ctx->sp < TVM_STACK_SIZE) {
                ctx->stack[ctx->sp++] = val;
            }
            break;
        }

        case OP_SUB: { // SUB (Stack: A, B -> Push A-B)
            if (ctx->sp >= 2) {
                int16_t b = ctx->stack[--ctx->sp];
                int16_t a = ctx->stack[--ctx->sp];
                ctx->stack[ctx->sp++] = a - b;
            }
            break;
        }

        case OP_JMP_POS: { // JMP_POS [offset] (Se Topo > 0)
            int16_t offset = fetch_int16(ctx);
            if (ctx->sp > 0) {
                int16_t val = ctx->stack[--ctx->sp]; // Consome a condição
                if (val > 0) {
                    ctx->pc += offset;
                }
            }
            break;
        }

        default:
            Serial.printf("[TVM] Erro: Opcode desconhecido 0x%02X\n", opcode);
            ctx->state = VM_STOPPED;
            break;
    }
}
