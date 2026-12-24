#ifndef KEYPAD_H
#define KEYPAD_H

/*
    Tastatura 4x3 a seifului, cu randurile pe PB8-PB11 si coloanele pe PB12-PB14.
    Un singur rand este activ LOW. Celelalte sunt in impedanta mare (open-drain).
    Coloanele au pull-up intern. O apasare stabila genereaza un singur eveniment.
*/

#include "stm32f1xx_hal.h"
#include <stdint.h>

class Keypad
{
    public:
        // Dimensiunile si timpii tastaturii sunt aceiasi pentru toate obiectele.
        // Cu static, constantele apartin clasei si nu ocupa loc in fiecare obiect.
        static constexpr uint8_t  KEYPAD_ROWS        = 4;    // numar randuri
        static constexpr uint8_t  KEYPAD_COLS        = 3;    // numar coloane
        static constexpr uint8_t  KEYPAD_BUFFER_SIZE = 8;    // cate taste pot astepta in buffer
        static constexpr uint32_t KEYPAD_DEBOUNCE_MS = 30;   // timp de stabilitate pentru antirebound
        static constexpr char     KEYPAD_NO_KEY      = '\0'; // valoare returnata cand nu exista tasta

        Keypad();

        // Activeaza ceasul portului GPIOB si configureaza pinii (randuri = iesiri,
        // coloane = intrari cu pull-up). Se apeleaza o singura data, la pornire.
        void begin();

        // Scaneaza tastatura si actualizeaza bufferul. Trebuie apelata periodic
        // din bucla principala (la fiecare 1 ms, cate un rand).
        void update();

        // Returneaza true daca exista cel putin o tasta in buffer.
        bool hasKey() const;

        // Scoate si returneaza cea mai veche tasta din buffer
        // ('0'-'9', '*', '#') sau KEYPAD_NO_KEY daca bufferul e gol.
        char getKey();
        // Spre deosebire de getKey(), nu consuma evenimentele din buffer.
        char tastaApasata() const { return stableKey_; }

        // Goleste bufferul (util dupa un PIN gresit sau la schimbarea ecranului).
        void clearBuffer();

    private:
        uint8_t randActiv;
        char tastaDetectata;

        // Pune o tasta in buffer; daca bufferul e plin, tasta se ignora.
        void pushKey(char key);

        char     keyBuffer_[KEYPAD_BUFFER_SIZE]; // buffer circular de taste
        uint8_t  bufferHead_;                    // pozitia de scriere
        uint8_t  bufferTail_;                    // pozitia de citire
        uint8_t  bufferCount_;                   // cate taste sunt in buffer

        char     lastRawKey_;                    // ultima citire bruta (inainte de debounce)
        char     stableKey_;                     // ultima tasta confirmata (dupa debounce)
        uint32_t lastChangeTimeMs_;              // momentul ultimei schimbari a citirii brute
};

#endif // KEYPAD_H
