#ifndef SYSTEM_H
#define SYSTEM_H

#include "stm32f1xx_hal.h"
#include <memory_handleError.h>
#include <stdint.h>

#define PAROLA_DEFAULT          "000000000000"
#define PAROLA_LUNGIME          12
#define FLASH_PAGINA            0x0801F800
#define MAX_INCERCARI           3
#define TIMP_BLOCARE_SECUNDE    300
#define MAGIC_SEIF              0x5AFE


enum class EroareSeif : uint8_t
{

    // ERORILE GENERALE ALE SEIFULUI;
    NicioEroare = 0,
    EroareCeas,
    EroareFlash,
    DateFlashInvalide,
    ParolaInvalida,
    ParolaVecheGresita

};

struct DateSeif {
    uint16_t magic;
    uint16_t suma_control;
    char parola[13];
    uint8_t parola_schimbata;
    uint8_t contor_parola_incorecta;
    uint8_t alarma;
    uint8_t blocat;
    uint8_t padding;
    uint16_t secunde_blocare;
};
class System {

    public:

        System();

        bool verifica_parola(const char* parola_introdusa);
        bool schimba_parola(const char* parola_veche, const char* parola_noua);
        bool este_parola_default();

        uint8_t get_contor_parola();
        void parola_gresita();
        void parola_corecta();

        bool este_alarma();
        void porneste_alarma();
        void opreste_alarma();

        bool este_blocat();
        uint16_t get_secunde_blocare();
        void actualizeaza_blocare(uint16_t secunde);

        EroareSeif getLastError();

    private:
        
        /*
            - Configurarea ceasului microcontrollerului la 72Mhz prin HSE extern de 8Mhz si PLL;
            - Conform datashet STM32F103CBT6;
        */
        // configureaza si activeaza ceasul microcontrollerului, folosind HSE si PLL;
        bool sys_clk_config();

        void flash_incarca();
        bool flash_salveaza();

        bool parola_valida(const char* parola);
        uint16_t calculeaza_suma(const uint8_t* date, uint16_t lungime);
        void setEroare(EroareSeif eroare);

        // Gestionarea erorilor HAL Flash;
        memory_handleError memoryError;
        EroareSeif ultimaEroare;

        // PAGINA 126 din Flash este alocata pentru memorarea var initializare;

        char parola[13];
        bool parola_schimbata;
        uint8_t contor_parola_incorecta;
        bool alarma;
        bool blocat;
        uint16_t secunde_blocare;
        
    protected:

};





#endif