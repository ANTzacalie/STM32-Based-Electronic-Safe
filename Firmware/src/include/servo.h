#pragma once
#include "stm32f1xx_hal.h"

/*
    Clasa Servo: servo SG90 pe PA1 = TIM2_CH2, PWM la 50 Hz.
    Perioada 20 ms, impuls 1 ms (0 grade) ... 2 ms (180 grade).
*/
class Servo
{
public:
    Servo();

    void init();                  // configureaza PA1 si TIM2 pentru PWM
    void setAngle(uint8_t angle); // 0..180 grade
    /*
        Nu exista metoda de verificare fizica........
    */

private:
    TIM_HandleTypeDef htim_;
};