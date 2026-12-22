#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f1xx_hal.h"

// Buzzer pasiv pe PB0 (TIM3_CH3), comandat prin tranzistor.
class Buzzer
{
    public:
        Buzzer();
        // Un singur bip, implicit la 2 kHz.
        void beep(uint32_t durationMs, uint32_t frequencyHz = 2000);
        // Repeta tonul si pauza pana la stop(). Pauza zero inseamna un singur bip.
        void startPattern(uint32_t onMs, uint32_t offMs, uint32_t frequencyHz = 2000);
        void stop();
        void update(); // Schedulerul gestioneaza doar durata si pauzele.

    private:
        void initializarePWM();
        void initializarePin();
        void comandaTon(bool enabled);

        TIM_HandleTypeDef htim3 = {};
        uint32_t durataTonMs = 0;
        uint32_t durataPauzaMs = 0;
        uint32_t momentSchimbareMs = 0;
        bool tonActiv = false;
};

#endif // BUZZER_H
