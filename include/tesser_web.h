#ifndef TESSER_WEB_H
#define TESSER_WEB_H

#include <Arduino.h>

void tesser_web_init();
// Função externa que vamos criar no main para receber o script
extern void load_new_script(uint8_t* data, size_t len);

#endif
