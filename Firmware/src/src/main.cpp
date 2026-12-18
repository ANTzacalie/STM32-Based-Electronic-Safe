#include "stm32f1xx_hal.h"
#include <Safe.h>
#include <Cititor_RFID.h>
#include <Display_SSD1306.h>
#include <Battery.h>
#include <keypad.h>
#include <led.h>
#include <buzzer.h>
#include <servo.h>
#include <GpioUtil.h> // ?

/*
 - Handler pentru intreruperea SysTick.
 - HAL_IncTick() incrementeaza contorul HAL
 - utilizat de HAL_Delay() si de timeout-uri.
 - daca nu lam declara, HAL_Delay poate sa nu se mai termine niciodata

 - extern "C" permite identificarea corecta a functiei de catre codul startup.
*/
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
}

void TEST_ADD(Cititor_RFID &cititor_mfrc522, Memorie_RFID &memorieRFID)
{

    // Verificam daca pagina Flash este goala inainte de inregistrare;
    volatile uint8_t paginaGoalaInitial = memorieRFID.paginaEsteGoala();

    // Asteptam pozitionarea cardului pe cititor;
    HAL_Delay(3000);

    // Executam procedura completa de inregistrare a cardului;
    volatile uint8_t cardInregistrat = cititor_mfrc522.stocareCard();

    // Retinem eventualele erori aparute la inregistrare;
    volatile EroareRFID eroareInregistrare = cititor_mfrc522.getUltimaEroare();

    // Verificam starea paginii Flash dupa inregistrare;
    volatile uint8_t paginaGoalaFinal = memorieRFID.paginaEsteGoala();

    // Structura pentru verificarea datelor salvate in Flash;
    DateCardRFID dateCard = {};

    // Recitim configuratia RFID si verificam integritatea acesteia;
    volatile uint8_t dateIncarcate = memorieRFID.incarcaDateCard(dateCard);

    // Retinem eventualele erori aparute la citirea memoriei;
    volatile RFID_MEM_ERR eroareMemorie = memorieRFID.getUltimaEroare();

    // Oprim repetarea procedurii de inregistrare;
    while (true)
    {
        __NOP();

        HAL_Delay(500);
    }

}


void TEST_VER(Cititor_RFID& cititor_mfrc522, Memorie_RFID& memorieRFID)
{

    // Permitem stabilizarea modulului RFID;
    HAL_Delay(100);

    // Structura pentru inspectarea configuratiei RFID din Flash;
    DateCardRFID dateCard = {};

    // Verificam existenta si integritatea configuratiei RFID;
    volatile uint8_t dateIncarcate = memorieRFID.incarcaDateCard(dateCard);

    // Retinem eventualele erori de memorie;
    volatile RFID_MEM_ERR eroareMemorie = memorieRFID.getUltimaEroare();

    // Contorizam rezultatele verificarilor;
    volatile uint32_t verificariReusite = 0;
    volatile uint32_t verificariEsuate = 0;

    // ############ TEST ############# //
    while (true)
    {
        // Executam procedura completa de autentificare RFID;
        volatile uint8_t cardAutorizat = cititor_mfrc522.verificaCard();

        // Retinem rezultatul verificarii;
        volatile EroareRFID eroareVerificare = cititor_mfrc522.getUltimaEroare();

        // Contorizam autentificarile reusite si esuate;
        if (cardAutorizat == 1)
        {
            verificariReusite++;
        }
        else
        {
            // Include si situatiile in care nu exista card;
            verificariEsuate++;
        }

        __NOP();

        // Intervalul;
        HAL_Delay(500);
    }

}


int main(void) 
{ 

    HAL_Init();
    Safe config_safe;

    Cititor_RFID cititor_mfrc522;
    Battery batt;
    Servo servo;
    Led led_verde(GPIOA, GPIO_PIN_8); 
    Led led_rosu(GPIOA, GPIO_PIN_9); 
    Buzzer buzz;
    Keypad keypad;
    
    while (true) 
    {
        
    } 
    
} 