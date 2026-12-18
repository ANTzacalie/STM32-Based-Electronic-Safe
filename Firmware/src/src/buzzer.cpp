#include <buzzer.h>
#include <GpioUtil.h>

Buzzer::Buzzer(GPIO_TypeDef* port, uint16_t pin)
    : port_(port), pin_(pin), mode_(IDLE), outputOn_(false),
      onMs_(0), offMs_(0), lastChangeMs_(0)
{
    init();
}

// Configureaza pinul ca iesire catre baza tranzistorului, buzzer oprit.
void Buzzer::init()
{
    GpioUtil_enableClock(port_);

    GPIO_InitTypeDef gpio = {};
    gpio.Pin   = pin_;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(port_, &gpio);

    setOutput(false);
}

// Scrie nivelul pe pin si retine starea curenta.
void Buzzer::setOutput(bool enabled)
{
    outputOn_ = enabled;
    HAL_GPIO_WritePin(port_, pin_, enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/*

    de ce nu incluzi apelare automata a update() daca tot vrei sa respecti durata de x ms, asta este o secventa

*/
// Un singur bip de durata data; oprirea se face in update().
void Buzzer::beep(uint32_t durationMs)
{
    mode_         = SINGLE;
    onMs_         = durationMs;
    lastChangeMs_ = HAL_GetTick();
    setOutput(true);
}

/*
    Poate fi mult mai simpla si mai usor de utilizat!
*/
// Bipuri repetate: onMs sunet, offMs pauza, pana la stop().
void Buzzer::startPattern(uint32_t onMs, uint32_t offMs)
{
    mode_         = PATTERN;
    onMs_         = onMs;
    offMs_        = offMs;
    lastChangeMs_ = HAL_GetTick();
    setOutput(true);
}

// Opreste orice sunet si sablon.
void Buzzer::stop()
{
    mode_ = IDLE;
    setOutput(false);
}

/*
    lipseste un while(1) pe undeva aici.....
*/
// Gestioneaza temporizarea bipurilor fara HAL_Delay.
void Buzzer::update()
{
    uint32_t now = HAL_GetTick();

    if (mode_ == SINGLE)
    {
        if (now - lastChangeMs_ >= onMs_) { stop(); }
    }
    else if (mode_ == PATTERN)
    {
        uint32_t wait = outputOn_ ? onMs_ : offMs_;
        if (now - lastChangeMs_ >= wait)
        {
            setOutput(!outputOn_);
            lastChangeMs_ = now;
        }
    }
}