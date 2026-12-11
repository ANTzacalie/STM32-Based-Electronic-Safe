#ifndef BATTERY_H
#define BATTERY_H

#include "stm32f1xx_hal.h"
#include <Safe.h>

enum class BATT_ERR : uint8_t
{
    NicioEroare = 0,
    TensiuneAnormala, // mai mare de 4.2V sau mai mica de 2V;
    InitializareEsuata,
    TensiuneZero, // cand se citeste 0V, asta indica functionare fara baterie;
    CitireEsuata 
};

/*
    Se ocupa cu initializarea pinului setat ca ADC pentru citirea tensiuni divizolului dintre doua rezistente de 10kOhmi legate la baterie pentru a estima un procent;
    | RDT_BATT          | Punct-Mijloc-RDT       | PA2 - pin 12   x    | GPIO input -> ADC                           |

    Procentele vor fi in functie de bateria cu lithiu Typ18650, min 3.2V, max 4.2V;

    Procentele de nivel aproximativ vor fi:

    - 3.2V -> 0% - 5%, seiful se va inchide din protectia incarcatorului;
    - [>= 3.50 && < 3.6V] -> 25%
    - [3.6V ; 3.75V] -> Typic 50%
    - [> 3.75V ; < 4.0V] -> 75%
    - [4.0V ; 4.2V] -> 100%

    ADC are precizie maxima de 12biti;
*/
class Battery
{

    public:
        Battery(Safe& seif);

        // intoarce procentajul bateriei;
        uint8_t procentBaterie()
        {
            citesteTensiuneBatt();
            return procentBatt();
        }

        // Returneaza ultima eroare inregistrata
        BATT_ERR getUltimaEroare() const
        {
            return ultimaEroare;
        }

        // se ocupa de erori;
        void handleErrors();

    private:

        ADC_HandleTypeDef handle_adc1 = {};
        void initializarePin();
        bool setupADC();
        
        // citim valoare in tensiune a bateriei;
        bool citesteTensiuneBatt();

        uint16_t VAL_RAW;
        uint8_t procentBatt();
        float VAL_TENSIUNE;

        BATT_ERR ultimaEroare = BATT_ERR::NicioEroare;
        void setEroare(BATT_ERR eroare) { ultimaEroare = eroare; }
    
    protected:
};

#endif