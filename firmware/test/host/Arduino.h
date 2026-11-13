#pragma once
#include <stdint.h>
#define IRAM_ATTR
#define OUTPUT 1
#define INPUT 0
#define HIGH 1
#define LOW 0
#define CHANGE 3
uint32_t millis();
uint32_t micros();
void pinMode(uint8_t, int);
void digitalWrite(uint8_t, int);
int digitalRead(uint8_t);
int digitalPinToInterrupt(uint8_t);
void attachInterrupt(int, void (*)(), int);
void noInterrupts();
void interrupts();

// Interface minima usada pelo main.cpp no teste de agendamento.
#define F(texto) texto
struct SerialHost {
  void begin(unsigned long) {}
  void println(const char*) {}
  template <typename... Args> void printf(const char*, Args...) {}
};
extern SerialHost Serial;
void yield();
