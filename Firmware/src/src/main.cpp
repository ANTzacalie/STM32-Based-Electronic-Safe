#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Memorie_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>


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

/*
    - Configurarea ceasului microcontrollerului la 72Mhz prin HSE extern de 8Mhz si PLL;
    - Conform datasheetul STM32F103CBT6;
*/
bool SystemClock_Config()
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

    // Configuram oscilatorul extern HSE de 8 MHz;
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;

    // Configuram PLL pentru obtinerea frecventei de 72 MHz;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    // PLLCLK = 8 MHz * 9 = 72 MHz;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        return false;
    }

    // Selectam ceasurile pe care le configuram;
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_HCLK   |
                                  RCC_CLOCKTYPE_PCLK1  |
                                  RCC_CLOCKTYPE_PCLK2;

    // Selectam PLL ca sursa principala de ceas;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;

    // AHB = 72 MHz;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

    // APB1 = 36 MHz;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;

    // APB2 = 72 MHz;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    // Aplicam configuratia ceasurilor;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        return false;
    }

    return true;
}

void MEMORIE_RFID_TEST(Memorie_RFID& memorieRFID)
{
    // Breakpoint;
    __NOP();
}

void BATT_TEST(Battery& batt)
{

    batt.citesteTensiuneBatt();
    
    volatile float tensiune_batt = batt.get_tensiune();
    
    

    // breakpoint;
    __NOP();
}

/*
    De testat procent baterie, miscare servo, aprindere leduri, beep/ton buzzer;
    ;;;;;;

*/


int main(void) 
{ 
    HAL_Init();

    // Initializam ceasurile microcontrolerului;
    if (!SystemClock_Config())
    {
        /// .......
    }

    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Memorie_RFID mem_mfrc522;
    Battery batt(config_safe);
   

    
    while (true) 
    {
        BATT_TEST(batt);
        HAL_Delay(2000);
    } 
    
} 