#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>
#include <led.h>
#include <buzzer.h>
#include <servo.h>
#include <scheduler.h>

/*
 - Handler pentru intreruperi gestionate de scheduler.h;
 - Handler pentru intreruperea SysTick.
 - HAL_IncTick() incrementeaza contorul HAL
 - utilizat de HAL_Delay() si de timeout-uri.
 - daca nu lam declara, HAL_Delay poate sa nu se mai termine niciodata;

 - extern "C" permite identificarea corecta a functiei de catre codul startup.
*/

extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
    scheduler_tick();
}

int main(void) 
{ 

    HAL_Init();
    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_rfid;
    Battery batt;
    // Construim perifericele dupa configurarea ceasului de catre Safe.
    static Servo servo;
    static Buzzer buzz;
    static Keypad keypad;
    Led leds;

    scheduler_init();
    // Un rand pe milisecunda, o scanare completa la 4 ms.
    scheduler_add([] { keypad.update(); }, 1);
    // Timerele genereaza PWM independent de verificarea duratelor.
    scheduler_add([] { buzz.update(); }, 1);
    scheduler_add([] { servo.update(); }, 10);

    while (true) 
    {
        scheduler_run();
    } 
    
}
