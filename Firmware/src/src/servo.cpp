#include <servo.h>

// Limitele impulsului in microsecunde (timerul numara in microsecunde).
// Limitele si calculul impulsului sunt static pentru ca doar servo.cpp
// are nevoie de ele. Celelalte fisiere folosesc direct clasa Servo.
static const uint32_t SERVO_MIN_PULSE_US = 1000;
static const uint32_t SERVO_MAX_PULSE_US = 2000;

static uint32_t calculeazaImpulsUs(uint8_t angle)
{
    return SERVO_MIN_PULSE_US + uint32_t(angle) * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) / 180;
}

Servo::Servo() : htim2()
{
    initializarePWM();
}

/*
    Timer clock: APB1 = 36 MHz, dar cum prescalerul APB1 e /2, timerele
    primesc 2 x 36 = 72 MHz.
    Prescaler 71  -> 72 MHz / 72 = 1 MHz (1 tick = 1 us)
    Period 19999  -> 20000 ticks = 20 ms = 50 Hz
    Valoarea din CCR2 = latimea impulsului in us.
*/
void Servo::initializarePWM()
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    // PA1 ca iesire alternativa (TIM2_CH2), push-pull.
    GPIO_InitTypeDef GPIO_InitStruct = {};
    GPIO_InitStruct.Pin   = GPIO_PIN_1;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    htim2.Instance           = TIM2;
    htim2.Init.Prescaler     = 71;
    htim2.Init.CounterMode   = TIM_COUNTERMODE_UP;
    htim2.Init.Period        = 19999;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim2);

    TIM_OC_InitTypeDef oc = {};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = calculeazaImpulsUs(CLOSED_ANGLE);
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim2, &oc, TIM_CHANNEL_2);

    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
}

// Converteste unghiul in latime de impuls si o scrie in registrul de comparare.
void Servo::setAngle(uint8_t angle)
{
    if (angle > 180)
    {
        angle = 180;
    }

    // O comanda manuala anuleaza revenirea programata anterior.
    durataDeschidereMs = 0;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, calculeazaImpulsUs(angle));
}

void Servo::open()
{
    setAngle(OPEN_ANGLE);
}

void Servo::close()
{
    setAngle(CLOSED_ANGLE);
}

// Durata include deplasarea. PWM ramane activ pentru mentinerea pozitiei.
void Servo::openFor(uint32_t durationMs)
{
    if (!durationMs)
    {
        close();
        return;
    }
    open();
    momentDeschidereMs = HAL_GetTick();
    durataDeschidereMs = durationMs;
}

void Servo::update()
{
    if (durataDeschidereMs && HAL_GetTick() - momentDeschidereMs >= durataDeschidereMs)
    {
        close();
    }
}
