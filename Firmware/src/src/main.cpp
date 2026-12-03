#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Memorie_RFID.h>
#include <Display_SSD1306.h>


/*
 - Handler pentru intreruperea SysTick.
 - HAL_IncTick() incrementeaza contorul HAL
 - utilizat de HAL_Delay() si de timeout-uri.
 - daca nu lam declara, HAL_Delay poate sa nu se mai termine niciodata

 - extern "C" permite identificarea corecta a functiei de catre codul startup.
*/
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
}


void MEMORIE_RFID_TEST(Memorie_RFID memorieRFID)
{

    // Breakpoint;
    __NOP();
}

int main(void)
{
    // Initializam infrastructura HAL.
    HAL_Init();

    Memorie_RFID memorieRFID;
    Cititor_RFID cititor_mfrc522;
    Display display_SSD1306; 

    uint8_t atqa[2] = {}; // Retine raspunsul la detectarea RFID-ului.
    uint8_t uid[5] = {}; // Retine datele UID de la primul nivel CL1.
    uint8_t sak = 0; // Retine raspunsul de selectare.
    uint8_t citit = 0; // Devine 1 daca UID-ul a fost citit.
    uint8_t selectat = 0; // Devine 1 daca selectarea a reusit.

    HAL_Delay(100); // Asteapta stabilizarea cititorului.
    
    if (display_SSD1306.begin() == false) // Verifica daca display-ul poate fi initializat.
    { // cazul initializarii esuate.
        while (true) // Opreste testul daca display-ul nu functioneaza.
        { 
            HAL_Delay(1000); 
        } 
    } 

    display_SSD1306.luminozitateMedie(); // Seteaza luminozitatea pentru test.
        
    while (true) // Repeta testul fara repornirea programului.
    { // Incepe un test nou.
        citit = 0; // Reseteaza rezultatul citirii precedente.
        selectat = 0; // Reseteaza rezultatul selectarii precedente.
        sak = 0; // Reseteaza raspunsul selectarii precedente.

        display_SSD1306.afiseazaCitireRFID(); // Afiseaza mesajul de asteptare RFID.

        while (cititor_mfrc522.detecteazaCard(atqa) == 0) // Asteapta detectarea unui RFID.
        { 
            HAL_Delay(100); 
        } 

        citit = cititor_mfrc522.citesteUID_CL1(uid); 

        if (citit == 1) 
        { 
            selectat = cititor_mfrc522.selecteazaCard_CL1(uid, sak); 
        } 

        if (citit == 1 && selectat == 1) 
        { 
            display_SSD1306.afiseazaMesaj("TEST RFID", "UID CL1 CITIT", "SELECT CL1 OK", ""); 
        } 
        else 
        { 
            display_SSD1306.afiseazaEroareRFID(); 
        } 

        HAL_Delay(2000); 

        if (cititor_mfrc522.resetareSesiuneRFID() == false) 
        { 
            display_SSD1306.afiseazaMesaj("EROARE RFID", "RESETARE SESIUNE", "REPORNITI TESTUL", ""); 
            while (true)
            { 
                HAL_Delay(1000); 
            } 
        } 

        MEMORIE_RFID_TEST(memorieRFID);
        HAL_Delay(100);
    } 

}
