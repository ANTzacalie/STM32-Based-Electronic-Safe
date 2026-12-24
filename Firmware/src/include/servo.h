#ifndef SERVO_H
#define SERVO_H

#include "stm32f1xx_hal.h"

// SG90 pe PA1 (TIM2_CH2), PWM la 50 Hz.
class Servo
{
    public:
        Servo();
        // Deplasare cu 90 de grade fata de pozitia de inchidere.
        void open();
        void close();
        // Revenirea este comandata de update() la expirarea duratei.
        void openFor(uint32_t durationMs);
        void update();
        void setAngle(uint8_t angle);

    private:
        // Unghiurile sunt comune tuturor obiectelor clasei.
        // Cu static, fiecare obiect evita sa pastreze o copie a acestor constante.
        static constexpr uint8_t CLOSED_ANGLE = 90;
        static constexpr uint8_t OPEN_ANGLE = CLOSED_ANGLE + 90;
        void initializarePWM();
        TIM_HandleTypeDef htim2;
        uint32_t momentDeschidereMs = 0;
        uint32_t durataDeschidereMs = 0;
};

#endif // SERVO_H
