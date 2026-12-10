#pragma once
#include "stm32f1xx_hal.h"

/*
    Clasa Led: comanda unui LED conectat la un pin GPIO (anod prin rezistor,
    HIGH = aprins). Suporta aprins/stins si clipire non-blocanta.
*/
class Led
{
public:
    Led(GPIO_TypeDef* port, uint16_t pin);

    void init();                        // configureaza pinul ca iesire, LED stins
    void on();
    void off();
    void startBlink(uint32_t periodMs); // clipeste cu perioada data (jumatate aprins, jumatate stins)
    void update();                      // se apeleaza periodic din bucla principala

private:
    GPIO_TypeDef* port_;
    uint16_t      pin_;
    bool          blinking_;
    uint32_t      halfPeriodMs_;
    uint32_t      lastToggleMs_;
};