#ifndef SAFE_H
#define SAFE_H

#include "stm32f1xx_hal.h"
#include <memory_handleError.h>
#include <stdint.h>


enum class EroareSeif : uint8_t
{

    // DE ADAUGA ERORILE GENERALE ALE SEIFULUI;

};


class Safe {

    public:

        Safe();

    private:
        /*
            - Configurarea ceasului microcontrollerului la 72Mhz prin HSE extern de 8Mhz si PLL;
            - Conform datasheetul STM32F103CBT6;
        */
        // configureaza si activeaza ceasul microcontrollerului, folosind HSE si PLL;
        bool sys_clk_config();

        // Gestionarea erorilor HAL Flash;
        memory_handleError memoryError;

        // PAGINA 126 din Flash este alocata pentru memorarea var initializare;

    protected:

};





#endif