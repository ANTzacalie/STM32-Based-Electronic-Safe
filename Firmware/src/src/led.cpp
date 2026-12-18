#include <led.h>
#include <GpioUtil.h>

// Constructorul doar retine pinul; hardware-ul se configureaza in init().
Led::Led(GPIO_TypeDef* port, uint16_t pin)
    : port_(port), pin_(pin), blinking_(false), halfPeriodMs_(0), lastToggleMs_(0)
{
    init();
}

// Configureaza pinul ca iesire push-pull si porneste cu LED-ul stins.
void Led::init()
{
    GpioUtil_enableClock(port_);

    GPIO_InitTypeDef gpio = {};
    gpio.Pin   = pin_;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(port_, &gpio);

    off();
}

// Aprinde LED-ul si opreste clipirea.
void Led::on()
{
    blinking_ = false;
    HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_SET);
}

// Stinge LED-ul si opreste clipirea.
void Led::off()
{
    blinking_ = false;
    HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_RESET);
}

/*

    Nu inteleg scopul acestei metode, noi avem nevoie doar sa controlam led_verde si led_rosu pentru pornit/inchis;
    REDUNDANT

*/
// Porneste clipirea; inversarea efectiva se face in update().
void Led::startBlink(uint32_t periodMs)
{
    blinking_     = true;
    halfPeriodMs_ = periodMs / 2;
    lastToggleMs_ = HAL_GetTick();
}

/*

    Nu inteleg scopul acestei metode, noi avem nevoie doar sa controlam led_verde si led_rosu pentru pornit/inchis;
    REDUNDANT

*/
// Inverseaza starea LED-ului cand a trecut jumatate de perioada (fara HAL_Delay).
void Led::update()
{
    if (!blinking_) { return; }

    uint32_t now = HAL_GetTick();
    if (now - lastToggleMs_ >= halfPeriodMs_)
    {
        HAL_GPIO_TogglePin(port_, pin_);
        lastToggleMs_ = now;
    }
}