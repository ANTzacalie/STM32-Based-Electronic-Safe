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

    
    // Breakpoint;
    __NOP();
}

int main(void) 
{ 
    HAL_Init();
    
    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_mfrc522;
    Battery batt(config_safe);
   

    while (true) 
    {
        //MEMORIE_RFID_TEST(mem_mfrc522);
        HAL_Delay(2000);
    } 
} 