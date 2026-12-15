#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Memorie_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>
#include <led.h>
#include <buzzer.h>
#include <servo.h>
#include <GpioUtil.h> // ?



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

void MEMORIE_RFID_TEST(Memorie_RFID& memorieRFID)
{
    
}

void test_keypad_servo_leds(Led& led, Buzzer& buzz, Servo& servo, Keypad& keypad) {

    // Breakpoint;
    __NOP();
}

int main(void) 
{ 
    HAL_Init();
    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_mfrc522;
    Battery batt;

    Servo servo;
    Led led(.....);
    Buzzer buzz(....);
    Keypad keypad;
    
    while (true) 
    {
        //MEMORIE_RFID_TEST(mem_mfrc522);
        test_keypad_servo_leds(led, buzz, servo, keypad);

        HAL_Delay(2000);
    } 
    
} 