#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>
#include <led.h>
#include <buzzer.h>
#include <servo.h>
#include <GpioUtil.h> // ?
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
    Servo servo;
    Led led_verde(GPIOA, GPIO_PIN_8); 
    Led led_rosu(GPIOA, GPIO_PIN_9); 
    Buzzer buzz;
    Keypad keypad;

    scheduler_init();

    // Model de utilizare scheduler;
    /*
        scheduler_add(task_battery, 1000);
        scheduler_add(task_keypad, 20);
    */

    while (true) 
    {
        scheduler_run();
    } 
    
} 