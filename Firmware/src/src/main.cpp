#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Memorie_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>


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

    // Bufferul pe care dorim sa il programam;
    uint8_t dateScriere[5] = {0xA7, 0x31, 0xE8, 0x42, 0xB9};

    // Bufferul pentru citirea datelor din Flash;
    uint8_t dateCitire[5] = {0};

    // Verificam starea initiala a paginii;
    volatile uint8_t paginaGoalaInainte = memorieRFID.paginaEsteGoala();

    // Programam bufferul de 5 octeti;
    volatile uint8_t dateScrise = memorieRFID.scrieDate(dateScriere, sizeof(dateScriere));

    // Salvam eroarea inainte de urmatoarea operatie;
    volatile RFID_MEM_ERR eroareScriere = memorieRFID.getUltimaEroare();

    // Citim datele din memoria Flash;
    volatile uint8_t dateCitite = memorieRFID.citesteDate(dateCitire, sizeof(dateCitire));

    volatile RFID_MEM_ERR eroareCitire = memorieRFID.getUltimaEroare();

    // Verificam daca bufferele sunt identice;
    volatile uint8_t dateIdentice = (dateScrise == 1 && dateCitite == 1);

    for (uint16_t i = 0; i < sizeof(dateScriere); i++)
    {
        if (dateScriere[i] != dateCitire[i])
        {
            dateIdentice = 0;
            break;
        }
    }

    // Verificam starea finala a paginii;
    volatile uint8_t paginaGoalaDupa = memorieRFID.paginaEsteGoala();

    // Breakpoint;
    __NOP();
}

int main(void) 
{ 
    HAL_Init(); 

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_mfrc522;
    Battery batt;
    Safe config_safe;

    while (true) 
    {
        MEMORIE_RFID_TEST(mem_mfrc522);
        HAL_Delay(2000);
    } 
} 