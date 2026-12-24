#ifndef APLICATIE_H
#define APLICATIE_H

#include "stm32f1xx_hal.h"
#include <System.h>
#include <Cititor_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>
#include <led.h>
#include <buzzer.h>
#include <servo.h>
#include <scheduler.h>
#include <ctime>


constexpr uint32_t APASARE_INCHIDERE_MS = 500;
constexpr uint32_t BEEP_SERVO_MS = 500;
constexpr uint32_t LED_ROSU_MS = 500;
constexpr uint32_t MESAJ_INCHIDERE_MS = 3000;
constexpr uint32_t APASARE_SETARI_MS = 10000;
constexpr uint32_t INACTIVITATE_MS = 30000;

enum class Ecran {
    Principal, Cod, CodSetari, Blocat, Mesaj, Deschidere, Deschis, Inchidere,
    Setari, CodCard, CodNou, Confirmare, Card, Limba, DataOra
};

// Obiectele sunt construite dupa HAL_Init(), in ordinea declararii.
// System configureaza ceasul procesorului inaintea perifericelor.
class Aplicatie
{
public:
    System config_system;
    Cititor_RFID cititor_mfrc522;
    Display oled;
    Battery batt;
    Servo servo;
    Buzzer buzz;
    Keypad keypad;
    Led leds;

    time_t ceas;
    uint32_t ultimaSecunda = HAL_GetTick(), ultimaCitire = 0, ultimaTasta = 0;
    uint32_t inceput = 0, apasare = 0;
    char ora[6] = {}, data[11] = {};
    char cod[PAROLA_LUNGIME + 1] = {}, vechi[sizeof(cod)] = {}, nou[sizeof(cod)] = {};
    uint8_t numarCifre = 0, segment = 0;
    bool cardPrezent = false, steluta = false;
    bool diezApasat = false;
    bool rosuAprins = false;
    Ecran ecran = Ecran::Principal;

    Aplicatie();
    void principal();
    void actualizeazaOra();
    void deschide();
    void mesaj();
    void actualizeazaTimp(uint32_t acum);
    bool afisareTemporara(uint32_t acum);
    bool verificaRFID(uint32_t acum);
    void setari(char tasta);
    void proceseazaTasta(char tasta, uint32_t acum);
};

#endif
