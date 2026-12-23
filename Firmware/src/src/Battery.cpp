#include<Battery.h>

Battery::Battery() 
{

    initializarePin();

    if(!setupADC())
    {
       
    }

}

void Battery::handleErrors()
{

    switch (ultimaEroare)
    {
        case BATT_ERR::InitializareEsuata:
            // Reinitializare, eventula reset?;
            break;
        case BATT_ERR::CitireEsuata:
            // Recitire;
            break;
        case BATT_ERR::TensiuneAnormala:
            // Mesaj bucla pe ecran, pana la rezolvare;
            break;
        case BATT_ERR::TensiuneZero:
            // Mesaj one_time pe ecran;
            break;

        default:
            __NOP();
            break;
    }

}

void Battery::initializarePin()
{

    // activam ceasul perifericului
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {};

    // Configutam GPIO_InitStruct cu setarile PA2 ca si intrare analogica;
    GPIO_InitStruct.Pin  = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;  // mod analog;
    GPIO_InitStruct.Pull = GPIO_NOPULL;         // dezactivam rezistentele interne;


    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

// Configurarea respectă modul de inițializare al driverului ADC al STM32F103 prin HAL furnizat de STMicroelectronics;
// Tot in setup facem si calibrarea;
bool Battery::setupADC()
{

    // Configurma prescaler pentru ceasul ADC;
    // PCLK2 = 72Mhz / 6 = 12Mhz;
    __HAL_RCC_ADC_CONFIG(RCC_ADCPCLK2_DIV6);

    // activam ceasul perifericului ADC1;
    __HAL_RCC_ADC1_CLK_ENABLE();

    // selectam perifericul ADC1;
    handle_adc1.Instance = ADC1;

    // Configurare parametrii ADC:
    handle_adc1.Init.ScanConvMode = ADC_SCAN_DISABLE;       // nu parcurgem mai multe canale ADC;
    handle_adc1.Init.ContinuousConvMode = DISABLE;          // asa putem executa o singura conversie la solicitarea noastra;
    handle_adc1.Init.DiscontinuousConvMode = DISABLE;       // dezactivam conversia discontinua, din acelas motiv ca la continua;
    handle_adc1.Init.ExternalTrigConv = ADC_SOFTWARE_START; // pornim conversia manual;
    handle_adc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;       // aliniere rez conversie la dreapta;
    handle_adc1.Init.NbrOfConversion = 1; // o singura conversie in secventa;

    // initializam perif. ADC1;
    if(HAL_ADC_Init(&handle_adc1) != HAL_OK)
    {
        setEroare(BATT_ERR::InitializareEsuata);
        return false;
    }

    // strucutra pentru configurare canal ADC;
    ADC_ChannelConfTypeDef ADC_Channel = {};

    ADC_Channel.Channel = ADC_CHANNEL_2; // corespunde pinului PA2;

    // Pozitia canalului in secventa de conversie, va ocupa prima;
    ADC_Channel.Rank = ADC_REGULAR_RANK_1;

    // fADC = 12Mhz => T_comp = (239.5 + 12.5)/12*10^6 = 21us;
    // Timpul maxim de esantionare, 239.5 cicluri de ceas ale ADC, adica o conversie la 21us;
    ADC_Channel.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;

    // aplicam config pe canal;
    if(HAL_ADC_ConfigChannel(&handle_adc1, &ADC_Channel) != HAL_OK)
    {
        setEroare(BATT_ERR::InitializareEsuata);
        return false;
    }

    // Calibram ADC folosind HAL;
    if(HAL_ADCEx_Calibration_Start(&handle_adc1) != HAL_OK) 
    {
        setEroare(BATT_ERR::InitializareEsuata);
        return false;
    }

    setEroare(BATT_ERR::NicioEroare);
    return true;

}

bool Battery::citesteTensiuneBatt()
{
    // Pornim conversia ADC;
    if (HAL_ADC_Start(&handle_adc1) != HAL_OK)
    {
        setEroare(BATT_ERR::CitireEsuata);
        return false;
    }

    // Conversia dureaza circa 21 us la 12 MHz. HAL revine cand rezultatul este
    // gata. Valoarea de 1 ms limiteaza asteptarea daca ADC-ul nu raspunde.
    if (HAL_ADC_PollForConversion(&handle_adc1, 1U) != HAL_OK)
    {
        HAL_ADC_Stop(&handle_adc1);

        setEroare(BATT_ERR::CitireEsuata);
        return false;
    }

    // Preluam valoarea RAW pe 12 biti;
    VAL_RAW = HAL_ADC_GetValue(&handle_adc1);

    // Oprim perifericul ADC;
    if (HAL_ADC_Stop(&handle_adc1) != HAL_OK)
    {
        setEroare(BATT_ERR::CitireEsuata);
        return false;
    }

    // Calculam tensiunea reala a bateriei;
    VAL_TENSIUNE = (VAL_RAW * 3.3f / 4095.0f) * 2.0f;

    setEroare(BATT_ERR::NicioEroare);

    return true;
}

/*
  Procentele de nivel aproximativ vor fi:

    - 3.2V -> 0% - 5%, seiful se va inchide din protectia incarcatorului;
    - [>= 3.50 && < 3.6V] -> 25%
    - [3.6V ; 3.75V] -> Typic 50%
    - [> 3.75V ; < 4.0V] -> 75%
    - [4.0V ; 4.2V] -> 100%

*/
uint8_t Battery::procentBatt()
{

    if(VAL_TENSIUNE >= 4) 
    {
        return 100; 
    } 
    else if (VAL_TENSIUNE >= 3.75f) 
    {
        return 75;
    } 
    else if (VAL_TENSIUNE >= 3.6f)
    {
        return 50;
    } 
    else if (VAL_TENSIUNE >= 3.45f)
    {
        return 25;
    } 
    else return 5;

}