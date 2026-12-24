
#ifndef CITITOR_RFID_H
#define CITITOR_RFID_H

// libraria HAL pentru familia STM32F100+
#include "stm32f1xx_hal.h"
#include <Memorie_RFID.h>
#include <stdint.h>
#include <cstring>

/*
 - O clasa enumerare pentru identificarea erorilor RFID.
 - Fiecare valoare reprezinta o situatie care poate aparea in timpul functionarii cititorului.
*/
enum class EroareRFID : uint8_t
{
    NicioEroare = 0,       // RFID: Functionare normala.
    InitializareEsuata,    // RFID: MFRC522 nu a fost initializat.
    EroareSPI,             // RFID: Comunicare SPI esuata.
    Timeout,               // RFID: Cititorul nu raspunde la timp.
    CardAbsent,            // RFID: Nu exista card detectat.
    AutentificareEsuata,   // RFID: Autentificarea Crypto1 a esuat.
    CardNeautorizat,       // RFID: Cardul nu este cel inregistrat.
    EroareCitire,          // RFID: Citirea cardului a esuat SAU citirea registrilor.
    EroareScriere,         // RFID: Scrierea cardului a esuat SAU scrierea registrilor.
    EroareFlash,           // RFID: Eroare la salvarea in memoria MCU SAU intoarcerea din.
    OperatieNeimplementata // RFID: NU EXISTA OPERATIA.
}; // OBS: HAL_OK nu inseamna ca transferul SPI a fost executat, nu garanteaza ca MFRC522 a raspuns corect, de aceea mereu verificam rezultatul cat putem de bine;

/*
  - Clasa Cititor_RFID
 
  - Gestioneaza comunicarea cu modulul MFRC522
  si autentificarea cardurilor MIFARE Classic 1K.
  #PROCEDURA DE IDENTIFICARE: REQA(card detection) → ATQA(raspunde reqa cu TypA activation info) → ANTICOLLISION → UID → SELECT;

  Ce trebuie sa faca:
  - Verifica daca un card este autorizat. 
    Returneaza:
     1 - Card autorizat.
     0 - Card neautorizat sau eroare.
  - Adauga un nou card, inlocuindul pe cel vechi in memeorie si rescrie KEY_A pe cardul nou;
    
*/
class Cititor_RFID {

    public:

      // Initializeaza modul RFID,
      /*
          - Va configura porturile(perifericele) necesare MFRC522;
          - Va configura comunicatia SPI cu MFRC522;
          - si registrele necesare functionarii cititorului;
      */
      Cititor_RFID();

      // Va citi din memoria Flash datele RFID existente si va folosi cititorul pentru autentificarea cartelei MIFARE Clasic 1k;
      uint8_t verificaCard();

      // Va inregistra un nou card sau reinprospata unul, dupa care va salva in memoria Flash(daca este necesar) datele configurate;
      uint8_t stocareCard();

      // Sterge credentialul seifului si restaureaza Key A implicita in sectorul 1.
      // Foloseste configuratia valida din Flash, fara sa o stearga. Returneaza 1
      // numai dupa verificarea cardului intr-o sesiune noua, altfel 0.
      uint8_t resetareCard();

      // Returneaza ultima eroare inregistrata
      EroareRFID getUltimaEroare() const {
          return ultimaEroare;
      }

      // Gestioneaza ultima eroare aparuta;
      void handleEroare();

      // returneaza versiunea hardware a MFRC522 gasita, returneaza zero daca SPI esueaza;
      uint8_t citesteVersiune(); 

      // testeaza comunicatia SPI prin scriere si citire.
      uint8_t testComunicareSPI();

      // citeste registrul specifica, *doar pt teste;
      uint8_t citesteRegistruTest(uint8_t reg);

      /*
        - Mai multe informatii in .cpp;
        - Trimite REQA si asteapta ATQA.
        - atqa - buffer pentru cei doi octeti receptionati.
        - Returneaza:
          -> 1 - Card detectat si raspuns ATQA valid.
          -> 0 - Card absent sau eroare.
      */
      uint8_t detecteazaCard(uint8_t atqa[2]);

      /*
        - Executa primul nivel de anticollision (CL1).
        - uidCL1 - Buffer de 5 octeti, forma -> 4 octeti identificare + 1 octet BCC.
        
        -Returneaza:
          -> 1 - Raspuns valid.
          -> 0 - Eroare sau timeout.
      */
      uint8_t citesteUID_CL1(uint8_t uidCL1[5]);

      /*
        - Comanda SELECT pentru Cascade Level 1 contine 9 octeti transmisi catre card, 7 de comanda si 2 octeti CRC_A: 93 70 UID0 UID1 UID2 UID3 BCC CRC_L CRC_H
        -> ultimi doi octeti sunt CRC_A folosit la verificarea integritati mesajului;

        - Calculeaza CRC_A folosind coprocesorul MFRC522.
          # date    - bufferul de date pentru calcul.
          # lungime - numarul de octeti.
          # crc     - buffer de 2 octeti: CRC_L, CRC_H.
        - Returneaza true la succes, false la eroare.
      */
      bool calculeazaCRC_A(const uint8_t *date, uint8_t lungime, uint8_t crc[2]);    
        
      uint8_t selecteazaCard_CL1(const uint8_t uidCL1[5], uint8_t &sak);

      // Autentifica accesul la un block folosind Key A;
      uint8_t autentificaBlocKeyA(uint8_t bloc, const uint8_t cheie[6], const uint8_t uid[4]);

      /*
        Inchide sesiunea Crypto1 si intrerupe temporar campul RF.
        La succes, antena este din nou activa si putem relua detectia.
        In timpul celor doua temporizari pot rula task-urile independente.
      */
      bool resetareSesiuneRFID();

      /*
        - Citeste cei 16 octeti ai unui bloc MIFARE Classic;
        - Necesita autentificarea prealabila a sectorului;
        - MIFARE 1K are 16 sectoare a cate 64 biti fiecare;
 
        - Returneaza:
          # 1 - Citire reusita si CRC valid;
          # 0 - Eroare;
      */
      uint8_t citesteBloc(uint8_t bloc, uint8_t date[16]);

      /*
       - Scrie 16 octeti intr-un bloc de date MIFARE Classic.
       - Necesita autentificarea prealabila a sectorului.
      
       -> 1 - Scriere reusita.
       -> 0 - Eroare.
      */
      uint8_t scrieBloc(uint8_t bloc, const uint8_t date[16]);

      /*
      
        - [FF 07 80(Access bits)] [69(GBP)] => Aceasta este configurația transport a MIFARE Classic,
        care permite modificarea Key A după autentificare.
        - Modifica Key A a unui sector MIFARE Classic 1K.
 
          sector     - sectorul care va fi modificat.
          uid        - UID-ul de 4 octeti al cardului selectat.
          cheieVeche - cheia folosita pentru autentificare.
          cheieNoua  - noua cheie de 6 octeti.
 
        - Returneaza 1 la succes, 0 la eroare.
      */
      uint8_t modificaKeyA(uint8_t sector, const uint8_t uid[4], const uint8_t cheieVeche[6], const uint8_t cheieNoua[6]);

    private:

        // Gestioneaza datele persistente ale cardului autorizat,
        // inclusiv generarea cheilor si a datelor de verificare;
        Memorie_RFID memorieRFID;

        // instanta eroare cu ultima eroare = 0 (default)
        EroareRFID ultimaEroare = EroareRFID::NicioEroare;

        // Structura speciala definita in HAL, care contine info necesare administrari SPI;
        // Handle HAL pentru perifericul SPI si starea comunicatiei cu modulul MRFC522;
        SPI_HandleTypeDef hspi1 = {};

        // Initializeaza circuitul RF de 13,56 Mhz, mai multe in .cpp;
        bool activareAntena();
        /*
          - Citeste un registru intern al MFRC522 prin SPI
            Are doi paramatrii:
              1. Adresa registrului;
              2. Variabila in care salvam rezultatul;
        */
        bool citireRegistru(uint8_t reg, uint8_t &val);

        // initializare pini prin HAl;
        void initializarePini();

        // initializare spi1 prin HAL;
        void initializareSPI();

        // Inregistreaza o eroare noua, folosita doar de clasa intern;
        void setEroare(EroareRFID eroare);

        // Scrie un octet intr-un registru MFRC522 prin SPI.
        bool scriereRegistru(uint8_t registru, uint8_t valoare);

        /*
          - Transmite un cadru complet catre card si verifica raspunsul ACK de 4 biti;
        */
        bool transmite_cu_ack(const uint8_t *date, uint8_t lungime);

        /*
           Detecteaza si selecteaza un card MIFARE Classic 1K;
           Accepta doar carduri cu UID de 4 octeti;
        */
        uint8_t selecteazaCard1K(uint8_t uid[RFID_UID_SIZE]);

        // Inchide sesiunea RFID si pastreaza eroarea care a cauzat esecul;
        uint8_t inchideSesiuneCuEroare(EroareRFID eroare);

        bool selecteazaCardSalvat(const DateCardRFID &card);

    protected:

};

#endif // CITITOR_RFID_H
