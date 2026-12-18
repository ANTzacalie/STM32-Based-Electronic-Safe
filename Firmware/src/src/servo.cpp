#include <servo.h>

// Limitele impulsului in microsecunde (timerul numara in microsecunde).
static const uint32_t SERVO_MIN_PULSE_US = 1000;
static const uint32_t SERVO_MAX_PULSE_US = 2000;

Servo::Servo() : htim_()
{
    init();
}

/*
    Timer clock: APB1 = 36 MHz, dar cum prescalerul APB1 e /2, timerele
    primesc 2 x 36 = 72 MHz.
    Prescaler 71  -> 72 MHz / 72 = 1 MHz (1 tick = 1 us)
    Period 19999  -> 20000 ticks = 20 ms = 50 Hz
    Valoarea din CCR2 = latimea impulsului in us.
*/
void Servo::init()
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    // PA1 ca iesire alternativa (TIM2_CH2), push-pull.
    GPIO_InitTypeDef gpio = {};
    gpio.Pin   = GPIO_PIN_1;
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);

    htim_.Instance           = TIM2;
    htim_.Init.Prescaler     = 71;
    htim_.Init.CounterMode   = TIM_COUNTERMODE_UP;
    htim_.Init.Period        = 19999;
    htim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim_);

    TIM_OC_InitTypeDef oc = {};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = (SERVO_MIN_PULSE_US + SERVO_MAX_PULSE_US) / 2; // pozitie initiala la mijloc
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim_, &oc, TIM_CHANNEL_2);

    HAL_TIM_PWM_Start(&htim_, TIM_CHANNEL_2);
}

// Converteste unghiul in latime de impuls si o scrie in registrul de comparare.
void Servo::setAngle(uint8_t angle)
{
    if (angle > 180) { angle = 180; }

    uint32_t pulse = SERVO_MIN_PULSE_US +
                     (uint32_t)angle * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) / 180;

    __HAL_TIM_SET_COMPARE(&htim_, TIM_CHANNEL_2, pulse);
}