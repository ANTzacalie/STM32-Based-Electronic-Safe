#pragma once
#include "stm32f1xx_hal.h"

/*
    Clasa Led: comanda unui LED conectat la un pin GPIO (anod prin rezistor,
    HIGH = aprins). Suporta aprins/stins si clipire non-blocanta.
*/
class Led
{
public:
    /*
        WARN
        Initializarea la constructorul clasei nu ar trebui sa aiba a face cu port sau pin, lista de 
        pini/porturi alocate celor doua leduri de semnalizare este in periferice_registre_pini.txt, nu ai respectat asta!!!

        PE LANGA ASTA, SUNT 2 LEDURI in total, DE CE SA CREEAM DOUA CLASE PT FIECARE SI LOGICA SEPARATA?
        CITESTE DIAGRAMA LOGICA DE FUNCTIONARE, CAT SI DIAGRAMA PRINCIPALA
    */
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