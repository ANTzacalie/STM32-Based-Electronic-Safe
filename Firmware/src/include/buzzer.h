#pragma once
#include "stm32f1xx_hal.h"

/*
    Clasa Buzzer: buzzer activ de 5 V comandat prin tranzistor de pe un pin GPIO
    (microcontrollerul nu poate alimenta buzzerul direct, vezi reguli.txt pct. 8).
    Suporta un bip scurt si un sablon repetat, ambele non-blocante.
*/
class Buzzer
{
public:
/*
    WARNING
    EXISTA UN SINGUR BUZZER, ce cauta port/pin in initializarea lui?
*/
    Buzzer(GPIO_TypeDef* port = GPIOB, uint16_t pin = GPIO_PIN_0);

    void init();
    void beep(uint32_t durationMs);                  // un singur bip
    void startPattern(uint32_t onMs, uint32_t offMs);// bipuri repetate
    void stop();
    void update();                                   // se apeleaza periodic din main

private:
    enum Mode { IDLE, SINGLE, PATTERN };

    void setOutput(bool enabled);

    GPIO_TypeDef* port_;
    uint16_t      pin_;
    Mode          mode_;
    bool          outputOn_;
    uint32_t      onMs_;
    uint32_t      offMs_;
    uint32_t      lastChangeMs_;
};