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
    HAL_Init(); 
    Display display_SSD1306; 

    if (display_SSD1306.begin() == false) 
    { 
        while (true) 
        { 
            HAL_Delay(1000); 
        } 
    } 

    if (display_SSD1306.luminozitateMedie() == false) 
    { 
        while (true) 
        { 
            HAL_Delay(1000); 
        } 
    } 

    while (true) 
    { 
        display_SSD1306.afiseazaCitireRFID(); 
        HAL_Delay(1000); 

        display_SSD1306.afiseazaRezultatRFID(true); 
        HAL_Delay(2000); 

        display_SSD1306.afiseazaRezultatRFID(false); 
        HAL_Delay(2000);

        display_SSD1306.afiseazaEroareRFID(); 
        HAL_Delay(2000);
    } 
} 