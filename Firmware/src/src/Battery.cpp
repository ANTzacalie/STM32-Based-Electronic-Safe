#include<Battery.h>

Battery::Battery() 
{

    if(initGPIO_ADC)
    {
        setEroare(BATT_ERR::InitializareEsuata);
    }


}


void Battery::initializarePin()
{

    __HAL_RCC_GPIOA_CLK_ENABLE();

    // Structura HAL pentru configurarea pinilor;
    GPIO_InitTypeDef GPIO_InitStruct = {};

    // Configutam GPIO_InitStruct cu setarile PA2 ca si intrare analogica;
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;  // mod analog;
    GPIO_InitStruct.Pull = GPIO_NOPULL;         // dezactivam rezistentele interne;

    // Setam folosind HAL in registrele GPIO ale micro. configuratia pentru PA2 pe portul A;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

void Battery::setupADC()
{

    

}