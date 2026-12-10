#pragma once
#include "stm32f1xx_hal.h"

/*
    Activeaza ceasul portului GPIO primit. Fara ceas activ, pinul
    nu poate fi configurat. Folosita de Led si Buzzer.
*/
inline void GpioUtil_enableClock(GPIO_TypeDef* port)
{
    if (port == GPIOA)      { __HAL_RCC_GPIOA_CLK_ENABLE(); }
    else if (port == GPIOB) { __HAL_RCC_GPIOB_CLK_ENABLE(); }
    else if (port == GPIOC) { __HAL_RCC_GPIOC_CLK_ENABLE(); }
}