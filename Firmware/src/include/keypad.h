#ifndef KEYPAD_H
#define KEYPAD_H

/*
 * Keypad.h
 * --------
 * Clasa pentru tastatura matriceala 4x3 a seifului (introducere PIN, comenzi).
 *
 * Principiu de functionare (scanare matriceala):
 *  - Cele 4 RANDURI (R1..R4) sunt iesiri. In repaus toate sunt HIGH.
 *  - Cele 3 COLOANE (C1..C3) sunt intrari cu pull-up intern (citesc HIGH
 *    cat timp nu e apasata nicio tasta).
 *  - Se pune pe rand fiecare rand pe LOW si se citesc coloanele. Daca o
 *    coloana citeste LOW, tasta de la intersectia (rand, coloana) e apasata.
 *
 * Pini (toti pe GPIOB):
 *    R1 = PB8   R2 = PB9   R3 = PB10  R4 = PB11
 *    C1 = PB12  C2 = PB13  C3 = PB14
 *
 * Antirebound (debounce): o tasta e acceptata doar daca ramane neschimbata
 * cel putin KEYPAD_DEBOUNCE_MS milisecunde. O apasare genereaza UN SINGUR
 * eveniment (nu se repeta cat timp tasta e tinuta apasata).
 *
 * Tastele acceptate se pun intr-un buffer circular, de unde restul
 * programului (clasa Safe) le citeste cu getKey().
 *
 * Foloseste exclusiv HAL pentru STM32 (fara librarii Arduino).
 */

#include "stm32f1xx_hal.h"
#include <stdint.h>

class Keypad {
public:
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
    // din bucla principala (la fiecare ~5-10 ms sau mai des).
    void update();

    // Returneaza true daca exista cel putin o tasta in buffer.
    bool hasKey() const;

    // Scoate si returneaza cea mai veche tasta din buffer
    // ('0'-'9', '*', '#') sau KEYPAD_NO_KEY daca bufferul e gol.
    char getKey();

    // Goleste bufferul (util dupa un PIN gresit sau la schimbarea ecranului).
    void clearBuffer();

private:
    // Scaneaza o data matricea. Returneaza caracterul tastei apasate sau
    // KEYPAD_NO_KEY. Daca sunt apasate mai multe taste, o ia pe prima gasita.
    char scanOnce();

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