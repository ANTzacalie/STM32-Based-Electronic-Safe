#ifndef MEMORIE_RFID_H
#define MEMORIE_RFID_H

#include <memory_handleError.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h> // rand() si srand();
#include <stm32f1xx_hal.h>
#include <stm32f1xx_hal_crc.h>

enum class RFID_MEM_ERR : uint8_t {

    NicioEroare = 0,

    // Erori privind parametrii functiilor;
    ParametruInvalid,
    PointerInvalid,
    LungimeInvalida,
    AdresaInvalida,
    AdresaNealiniata,
    MemorieInsuficienta,

    // Erori privind controlerul Flash;
    DeblocareEsuata,
    BlocareEsuata,
    FlashOcupat,
    FlashProtejat,
    Timeout,

    // Erori privind operatiile asupra memoriei;
    PaginaGoala,
    PaginaNegolita,
    StergereEsuata,
    ScriereEsuata,
    CitireEsuata,
    VerificareStergereEsuata,
    VerificareScriereEsuata,

    // Erori privind datele RFID stocate;
    DateInexistente,
    DateInvalide,
    DateCorupte,
    SemnaturaInvalida,
    VersiuneIncompatibila,
    CRCInvalid,

    // Erori privind perifericul hardware CRC;
    InitializareCRCEsuata,

    // Erori de uz in testari/impl incomp.;
    OperatieNeimplementata,
    EroareNecunoscuta

};

////////////////////////////////////////////////////////
// Identificatorul unei configuratii RFID;
// In memoria little-endian formeaza caracterele "RFID";
// Aici static limiteaza numele constantelor la fiecare fisier .cpp care
// include antetul. constexpr permite folosirea valorilor la compilare.
static constexpr uint32_t RFID_MAGIC = 0x44494652U;

// Versiunea curenta a structurii de date;
static constexpr uint8_t RFID_DATA_VERSION = 1U;

// Dimensiunile datelor specifice MIFARE Classic;
static constexpr uint8_t RFID_UID_SIZE = 4U;
static constexpr uint8_t RFID_KEY_SIZE = 6U;
static constexpr uint8_t RFID_CREDENTIAL_SIZE = 16U;

/*
 * Structura pentru memorarea persistenta a unui card RFID autorizat;

 - Organizarea datelor pentru operatiile RFID;
    Avem la dispozitie 1024 octeti, din care vom folosi doar 36 octerit in urmatoarea structura:
        -[4byts]  magic: Identifica existenta unei configuratii RFID inregistrate in Flash;
        -[1byts]  versiune: Versiune structura;
        -[1byts]  rezervat: RESERVED;
        -[4byts]  uid card autorizat;
        -[6byts]  keyA: cheia sectorului 1 al cardului MIFARE 1K;
        -[16byts] credential: datele de verificare memorate pe card;
        -[4byts]  crc32: verifica integritatea datelor din Flash;
*/
struct DateCardRFID
{
    uint32_t magic;
    uint8_t  versiune;
    uint8_t  rezervat;
    uint8_t  uid[RFID_UID_SIZE];
    uint8_t  keyA[RFID_KEY_SIZE];
    uint8_t  credential[RFID_CREDENTIAL_SIZE];
    uint32_t crc32;
};

// verifica la timpul compilari ca DateCardRFID ocupa 36 de bytes, daca nu are 36, compilarea va esua si va fi afisat un mesaj de eroare;
static_assert(sizeof(DateCardRFID) == 36, "Dimensiune invalida DateCardRFID!");

// verifica la timpul compilaro ca CRC32 
static_assert(offsetof(DateCardRFID, crc32) == 32,  "Pozitie invalida CRC32!");

/*
    #Scrie si citeste din memorie informatiile necesare auth MIFARE Classic 1K;
    #Se ocupa de toate operatiile pe memoria R/W in legatura cu auth cu MFRC522;

    - Pentru APM32F103CBT6 / STM32F103CBT6 conform datasheet, avem 128 KB Flash,
    organizați în pagini de câte 1 KB(1024 octeti), in toal 128 pagini.

    // Firmware: 0x08000000 - 0x0801F7FF;
    // Pagina 127 (index 126): 0x0801F800 - 0x0801FBFF;
    // Pagina 128 (index 127): 0x0801FC00 - 0x0801FFFF;
    
    - In configuratia actuala([si alte date vor fi stocate, asa ca paginile vor arata diferit in final]), din acest spatiu voi lua o
    pagina(o vom rezerva), mai exact ultima 0x0801FC00(ADR_INCEPUT) - 0x0801FFFF(ADR_SFARSIT);

    - 1KB fiind marimea intreaga a sectoarelor MIFARE Classic 1K, deci avem spatiul necesar pentru a realiza orice
    operatie de scriere/citire/auth din memorie cu MFRC522 pe MIFARE Classic 1K;

    #Adresa paginii[ADR_INCEPUT] = 0x08000000  + (IndexPagina x 1024);
    #Adresa paginii[ADR_SFARSIT] = ADR_INCEPUT + 1KB - 1;

    ### Memoria Flash funcționează diferit față de RAM:
        - Prin programare putem transforma biții din 1 în 0.
        - Prin ștergere putem readuce biții din 0 în 1.

*/
class Memorie_RFID
{

    public:

        Memorie_RFID();

        RFID_MEM_ERR getUltimaEroare() const {
            return ultimaEroare;
        }

        /*
         - Genereaza datele necesare inregistrarii unui card RFID;
         - Completeaza campurile Key A si credential din structura primita;
        */
        uint8_t genereazaDateCard(DateCardRFID &dateCard);

        /*
            - Verifica daca pagina flash rezervata este complet stearsa(contine doar 0xFF);
                => 1 - Pagina este goala;
                => 0 - exista date in pagina;
        */ 
        uint8_t paginaEsteGoala() const; // membrii nu pot fi modificati, read only;

        // se foloseste de HAL_FLASHEx_Erase pentru a sterge pagina 128(daca luam de la 0, pag 127);
        uint8_t stergePaginaRez_RFID();

        // Scrie un buffer de octeti in pagina Flash rezervata RFID;
        // Pagina trebuie sa fie stearsa inainte de a scrie datele;
        uint8_t scrieDate(const uint8_t* date, uint16_t lungime);

        // Citeste un numar de octeti din pagina 128 rezervata pentru datele RFID;
        uint8_t citesteDate(uint8_t* date, uint16_t lungime);

        // Calculeaza CRC32 pentru structura RFID;
        uint8_t calculeazaCRC32(const DateCardRFID &dateCard, uint32_t &rezultatCRC);

        // Salveaza configuratia unui card RFID in memoria Flash;
        uint8_t salveazaDateCard(const DateCardRFID &dateCard);

        // Citeste si valideaza configuratia RFID din memoria Flash;
        uint8_t incarcaDateCard(DateCardRFID &dateCard);

    private:

        // Gestionarea erorilor HAL Flash;
        memory_handleError memoryError;

        // erori in lucrul cu memoria pentru cititorul RFID;
        RFID_MEM_ERR ultimaEroare = RFID_MEM_ERR::NicioEroare;

        // Inregistreaza o eroare noua, folosita doar de clasa intern;
        void setEroare(RFID_MEM_ERR eroare);

        // constexpr spune compilatorului sa seteaza valoarea in variabla la compilare, nu la runtime;
        // Adresa primei locatii din pagina 127;
        // Parametrii paginii Flash sunt aceiasi pentru toate obiectele.
        // Cu static, constantele apartin clasei si nu ocupa loc in fiecare obiect.
        static constexpr uint32_t ADRESA_FLASH = 0x0801FC00U;

        // Dimensiunea paginii flash este de 1KB;
        static constexpr uint32_t DIMENSIUNE_PAGINA = 1024U;

        // Numarul de octeti utilizati pentru calculul CRC32;
        static constexpr uint32_t CRC_DATA_SIZE = offsetof(DateCardRFID, crc32);

        // Numarul de cuvinte de 32 biti procesate de periferic;
        static constexpr uint32_t CRC_WORD_COUNT = CRC_DATA_SIZE / sizeof(uint32_t);

        // Verificam daca datele sunt divizibile in cuvinte de 32 biti;
        static_assert(CRC_DATA_SIZE % sizeof(uint32_t) == 0, "Dimensiune incompatibila cu perifericul CRC!");

        // Verifica integritatea si validitatea structurii RFID;
        uint8_t valideazaDateCard(const DateCardRFID &dateCard);

        // Genereaza octeti aleatorii pentru configuratia RFID;
        uint8_t genereazaDateAleatorii(uint8_t *date, uint16_t lungime);

        // Genereaza o noua cheie Key A;
        uint8_t genereazaKeyA(uint8_t keyA[RFID_KEY_SIZE]);

        // Genereaza un nou credential RFID;
        uint8_t genereazaCredential(uint8_t credential[RFID_CREDENTIAL_SIZE]);

        // Seed individual configurat la programarea microcontrollerului;
        static constexpr uint32_t RANDOM_SEED = 0xA73F91C2U;

        // Retinem daca generatorul a fost deja initializat;
        bool generatorInitializat = false;

    protected:
    
};

#endif