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

int main(void) 
{ 
    HAL_Init();
    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_mfrc522;
    Battery batt;

    Servo servo; servo.init();
    Led led_verde(GPIOA, GPIO_PIN_8); led_verde.init();
    Led led_rosu(GPIOA, GPIO_PIN_9); led_rosu.init();
    Buzzer buzz(GPIOB, GPIO_PIN_0); buzz.init();
    Keypad keypad; keypad.begin();
    
    while (true) 
    {
        keypad.update();

        HAL_Delay(100);
        
        volatile char caracter_citit = keypad.getKey();
        

        __NOP();
    } 
    
} 