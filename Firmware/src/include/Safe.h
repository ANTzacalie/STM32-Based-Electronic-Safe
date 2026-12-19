#ifndef SAFE_H
#define SAFE_H

#include "stm32f1xx_hal.h"
#include <memory_handleError.h>
#include <stdint.h>

#define PAROLA_DEFAULT   "000000000000"
#define PAROLA_LUNGIME   12
#define FLASH_PAGINA     0x0801F800

enum class EroareSeif : uint8_t
{

    // DE ADAUGA ERORILE GENERALE ALE SEIFULUI;

};

struct DateSeif {
    char parola[13];
    uint8_t schimbata;
};
class Safe {

    public:

        Safe();

        bool verifica_parola(const char* parola_introdusa);
        bool schimba_parola(const char* parola_veche, const char* parola_noua);
        bool este_parola_default();

    private:
        
        /*
            - Configurarea ceasului microcontrollerului la 72Mhz prin HSE extern de 8Mhz si PLL;
            - Conform datasheetul STM32F103CBT6;
        */
        // configureaza si activeaza ceasul microcontrollerului, folosind HSE si PLL;
        bool sys_clk_config();

        void flash_incarca();
        bool flash_salveaza();

        // Gestionarea erorilor HAL Flash;
        memory_handleError memoryError;

        // PAGINA 126 din Flash este alocata pentru memorarea var initializare;

        char parola[13];
        bool parola_schimbata;
        
    protected:

};





#endif