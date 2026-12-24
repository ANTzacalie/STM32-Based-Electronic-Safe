#include "buzzer.h"

Buzzer::Buzzer()
{
    initializarePWM();
    initializarePin();
}

void Buzzer::initializarePWM()
{
    __HAL_RCC_TIM3_CLK_ENABLE();

    // APB1 /2 in System::sys_clk_config -> TIM3 la 72 MHz, un pas de 1 us.
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 71;
    htim3.Init.Period = 499;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim3);

    TIM_OC_InitTypeDef channel = {};
    channel.OCMode = TIM_OCMODE_PWM1;
    channel.OCPolarity = TIM_OCPOLARITY_HIGH;
    channel.Pulse = 0;
    HAL_TIM_PWM_ConfigChannel(&htim3, &channel, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
}

void Buzzer::initializarePin()
{
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {};
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

// PWM la aproximativ 50% pentru ton, 0% pentru liniste.
// UG aplica imediat comparatia si reporneste perioada de la zero.
void Buzzer::comandaTon(bool enabled)
{
    tonActiv = enabled;
    htim3.Instance->CCR3 = enabled ? (htim3.Instance->ARR + 1) / 2 : 0;
    htim3.Instance->EGR = TIM_EGR_UG;
}

void Buzzer::beep(uint32_t durationMs, uint32_t frequencyHz)
{
    startPattern(durationMs, 0, frequencyHz);
}

void Buzzer::startPattern(uint32_t onMs, uint32_t offMs, uint32_t frequencyHz)
{
    stop();
    // Domeniul audio acceptat incape in registrul ARR de 16 biti.
    if (!onMs || frequencyHz < 20 || frequencyHz > 20000)
    {
        return;
    }

    htim3.Instance->ARR = (1000000U + frequencyHz / 2) / frequencyHz - 1;
    durataTonMs = onMs;
    durataPauzaMs = offMs;
    momentSchimbareMs = HAL_GetTick();
    comandaTon(true);
}

void Buzzer::stop()
{
    durataTonMs = 0;
    comandaTon(false);
}

void Buzzer::update()
{
    if (!durataTonMs)
    {
        return;
    }
    const uint32_t now = HAL_GetTick();
    if (now - momentSchimbareMs < (tonActiv ? durataTonMs : durataPauzaMs))
    {
        return;
    }

    // Fara pauza, secventa se termina dupa primul bip.
    if (!durataPauzaMs)
    {
        stop();
        return;
    }
    comandaTon(!tonActiv);
    momentSchimbareMs = now;
}
