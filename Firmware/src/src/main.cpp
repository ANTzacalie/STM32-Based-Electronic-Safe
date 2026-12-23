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

// Intreruperea tine doar timpul. Toate task-urile ruleaza in contextul main.
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
    scheduler_tick();
}


int main(void)
{
    HAL_Init();
    Safe config_safe;

    // Safe configureaza ceasul inainte de initializarea perifericelor.
    static Cititor_RFID cititor_mfrc522;
    static Display oled;
    Battery batt;
    static Servo servo;
    static Buzzer buzz;
    static Keypad keypad;
    Led leds;

    scheduler_init();
    // true permite acestor trei task-uri sa ruleze si in scheduler_yield().
    scheduler_add([] { keypad.update(); }, 1, true); // Un rand la 1 ms.
    scheduler_add([] { buzz.update(); }, 1, true);
    scheduler_add([] { servo.update(); }, 10, true);


    while (true)
        scheduler_run();
}
