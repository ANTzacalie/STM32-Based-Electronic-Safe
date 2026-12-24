
#include <Cititor_RFID.h>
#include <MFRC522_Const.h>
#include "scheduler.h"

using namespace MFRC522_Const;

// In configuratia de transport putem pastra Key B la rescrierea trailerului.
// Verificarea este folosita doar aici, deci static limiteaza numele la acest fisier.
static bool areAccesTransport(const uint8_t trailer[16])
{
    return trailer[6] == TransportAccessByte6 &&
           trailer[7] == TransportAccessByte7 &&
           trailer[8] == TransportAccessByte8;
}

// Se executa utomat la creearea unui obiect de tip Cititor_RFID
Cititor_RFID::Cititor_RFID()
{

    // conf. pini necesari mfrc522
    initializarePini();

    // configurare periferic SPI1
    initializareSPI();

    // daca nu exista nicio eroare, putem continua la initializarea antenei;
    if (getUltimaEroare() == EroareRFID::NicioEroare)
    {
        activareAntena();

        /*
            - TxASKReg (0x15), bitul 6, activam modulatia 100% ASK pentru comunicarea Type A.
            - Conform datasheet pagina 51;
        */
        scriereRegistru(TxASKReg, Force100ASK);
    }
}

/*
 - Configureaza pinii GPIO ai modulului MFRC522:
   - PA4 - NSS (Slave Select), activ LOW.
   - PB5 - RESET, activ LOW.
   - PA5 - SCK:  Clock generat de microcontroller.
   - PA6 - MISO: Date primite de la MFRC522.
   - PA7 - MOSI: Date trimise catre MFRC522.
*/
void Cititor_RFID::initializarePini()
{

    // Activam ceasul pentru porturile A SI B [GPIO]
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // Setam pini NSS SI RESET pentru nivelul HIGH;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);

    // Structura HAL pentru configurarea pinilor;
    GPIO_InitTypeDef GPIO_InitStruct = {};

    // Configutam GPIO_InitStruct cu setarile PIN_4 ca iesire digitala;
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; // Push-Pull output only;
    GPIO_InitStruct.Pull = GPIO_NOPULL;         // Nu activam rezistente de pull-up/pull-down;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    // Setam folosind HAL in registrele GPIO ale MICROCONTROLLERULUI configuratia pentru PA4 pe portul A;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // Configuram PB5 la fel ca si PA4, iesire digitala;
    // Asa ca nu mai trebuie sa creeam alt struct, doar schimbam PIN;
    GPIO_InitStruct.Pin = GPIO_PIN_5;

    // Setam cu HAL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // Pentru interfata SPI;
    GPIO_InitTypeDef SPI_GPIO_Init = {};

    // PA5 si PA7 sunt iesiri controlat de perifericul SPI_1;
    // Merg ambii initializati deodata pt ca sunt din acelasi port(A);
    SPI_GPIO_Init.Pin = GPIO_PIN_5 | GPIO_PIN_7;
    // alternate push_pull, microcontrollerul permite SPI sa controleze pinii PA5&7, fara sa schimbam manual starea lor prin HAL;
    SPI_GPIO_Init.Mode = GPIO_MODE_AF_PP;
    SPI_GPIO_Init.Speed = GPIO_SPEED_FREQ_HIGH; // viteza mare

    // Aplicam configuratia pentru pa5&7;
    HAL_GPIO_Init(GPIOA, &SPI_GPIO_Init);

    // PA6 este intrare;
    SPI_GPIO_Init.Pin = GPIO_PIN_6;
    SPI_GPIO_Init.Mode = GPIO_MODE_INPUT; // doar intrare;
    SPI_GPIO_Init.Pull = GPIO_NOPULL;

    // Aplicam configuratia pentru PA6;
    HAL_GPIO_Init(GPIOA, &SPI_GPIO_Init);
}

/*
  - Conform datasheet MFRC522, sectiunea 8.1.2, cititorul comunica prin SPI si functioneaza ca Slave, Microcontrollerul fiind necesar sa fie Master, adica el controleaza comunicatia.
  - Initializarea perifericului SPI1.
  - Configureaza SPI1 in modul Master, pentru comunicarea cu MFRC522.

  [Parametru] [Valoare] [Explicație]
   Mode        MASTER    MCU controlează comunicația
   Direction   2LINES    Transmitere și recepție
   DataSize    8BIT      Transferăm câte 8 biți
   CPOL        LOW       Ceasul este LOW în repaus
   CPHA        1EDGE     Citirea pe primul front
   NSS         SOFT      Controlăm manual PA4
   Prescaler   16        Divizăm frecvența SPI
   FirstBit    MSB       Transmitem bitul cel mai semnificativ primul

   - CPOL = 0 și CPHA = 0 reprezintă SPI Mode 0, compatibil cu MFRC522.

   SPI FULL DUPLEX
*/
void Cititor_RFID::initializareSPI()
{

    // Activam ceasul pentru perifericul SPI1;
    __HAL_RCC_SPI1_CLK_ENABLE();

    // Selectam perifericul SPI1 in hspi;
    hspi1.Instance = SPI1;

    // Punem microcontrollerul ca master;
    hspi1.Init.Mode = SPI_MODE_MASTER;

    // Transmitem si receptionam date pe 8 biti(1 byte);
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;

    // SPI Mode 0 -> CPOL = 0, CPHA = 0, conform datashetului NXP pentru MFRC522, linia trebuie sa fie LOW si phase 1EDGE pentru modul 0;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;

    // Controlam manual NSS(CHIP-SELECT) prin GPIO PA4;
    hspi1.Init.NSS = SPI_NSS_SOFT;

    // Frecventa SPI = PCLK2 / 16;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;

    // Transmitem mai intai bitul cel mai semnificativ MSB;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;

    // Dezactivam protocolul TI, folosim SPI clasic de la Motorola;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;

    // Nu folosim CRC hardware pentru transferul SPI, asa ca il dezactivam;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7; // val de configurare, neutilizata;

    // Aplicam configuratia pe registrele SPI1 cu HAL si verificam rezultatul;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) // daca HAL_SPI_Init nu intoarce HAL_OK la configuratia hspi1, inseamna ca SPI1 a esuat;
    {
        setEroare(EroareRFID::InitializareEsuata);
    }

}

/*
  - Citeste un registru intern al MFRC522.
  - Comunicatia foloseste SPI1 si NSS controlat manual.
  - Intr-o citire de registru, primul octet transmis este adresa, iar al doilea generează impulsurile de ceas necesare pentru primirea datelor. Primul octet recepționat este ignorat.
 */
bool Cititor_RFID::citireRegistru(uint8_t reg, uint8_t &val)
{

    /*
       Formatul adresei SPI pentru citire:
       Bit 7    = 1 (operatie READ)
       Biti 6:1 = adresa registrului
       Bit 0    = 0

    */
    // Buffer pentru datele transmise;
    uint8_t dateTrimise[2] = {static_cast<uint8_t>(SPI_ReadMask | ((reg & SPI_AddressMask) << SPI_AddressShift)), SPI_DummyByte};

    // Buffer pentru datele receptionate;
    uint8_t datePrimite[2] = {0};

    // In timpul asteptarii unui raspuns, citim repetat registrul de intreruperi.
    // Cedam executia inainte de a selecta cititorul, cat timp NSS este HIGH.
    // Astfel, niciun task nu se interpune intre adresa registrului si valoarea lui.
    scheduler_yield();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

    /*
      Trimitem doi octeti:
      1. Adresa registrului.
      2. Octet "dummy" pentru a genera ceasul SPI necesar receptionarii valorii registrului.
     DIN HAL:
     Transmit and Receive an amount of data in blocking mode.

     Parameters:
        hspi – pointer to a SPI_HandleTypeDef structure that contains the configuration information for SPI module.
        pTxData – pointer to transmission data buffer
        pRxData – pointer to reception data buffer
        Size – amount of data to be sent and received
        Timeout – Timeout duration

     Return values:
     HAL status
    */
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(
        &hspi1, // adm. SPI
        dateTrimise,
        datePrimite,
        2,            // 2 bytes
        SPI_TimeoutMs
    );

    // Incheiem tranzactia SPI: NSS devine HIGH;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

    // Verificam daca transferul SPI a esuat;
    if (status != HAL_OK)
    {
        if (status == HAL_TIMEOUT)
            setEroare(EroareRFID::Timeout);
        else
            setEroare(EroareRFID::EroareSPI);

        return false;
    }

    // Al doilea octet(byte) contine valoarea registrului;
    val = datePrimite[1];

    // Transferul SPI sa executat cu succes;
    setEroare(EroareRFID::NicioEroare);

    return true;
}

/*
  - Citim un registru prin functia SPI deja implementata in clasa.
*/
uint8_t Cititor_RFID::citesteRegistruTest(uint8_t adresa)
{
    uint8_t valoare = SPI_ReadErrorValue;

    // Citim registrul solicitat.
    if (!citireRegistru(adresa, valoare))
    {
        // Transfer SPI esuat, folosim 0xFF ca identificator.
        return SPI_ReadErrorValue;
    }

    return valoare;
}

/*
    - Scrie o valoare intrun registru MFRC522,
    - Formatul SPI -> bit 7 = 0 pentru WRITE, biti 6:1 = adresa, bit 0 = 0.
*/
bool Cititor_RFID::scriereRegistru(uint8_t reg, uint8_t val)
{

    // static cast este folosit ca sa nu avem warning de conversie implicita de la int(operatia &, apoi <<) la uint8_t;
    uint8_t date[2] = {static_cast<uint8_t>((reg & SPI_AddressMask) << SPI_AddressShift), val};

    // La umplerea FIFO scriem mai multi octeti pe rand. Putem servi tastatura
    // intre doua scrieri, inainte sa coboram NSS pentru urmatoarea tranzactie.
    scheduler_yield();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

    // Trimitem adresa si valoarea registrului;
    HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, date, 2, SPI_TimeoutMs);

    // Eliberam cititorul: NSS = HIGH;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

    // Verificam rezultatul transferului catre MFRC522;
    if (status != HAL_OK)
    {

        if (status == HAL_TIMEOUT)
            setEroare(EroareRFID::Timeout);
        else
            setEroare(EroareRFID::EroareSPI);

        return false;
    }

    return true;
}

/*
 - Citeste registrul VersionReg (adresa 0x37)
 - pentru identificarea cititorului MFRC522.

    Va returna conform doc. NXP:
        1.0x91 pentru MFRC522 V1.0;
        2.0x92 pentru MFRC522 V2.0;
        3.Pot fi si alti bytes, precum 0x82(Clona) etc....
*/
uint8_t Cititor_RFID::citesteVersiune()
{

    uint8_t versiune = 0;

    // Executam citirea registrului VersionReg;
    if (!citireRegistru(VersionReg, versiune))
    {
        // eroarea spi a fost deja inreg etc...;
        return 0;
    }

    if (versiune != Version_NXP_1_0  && versiune != Version_NXP_2_0  &&
        versiune != Version_Other_82 && versiune != Version_Other_90 &&
        versiune != Version_Other_88 && versiune != Version_Other_89 &&
        versiune != Version_Other_B2)
    {
        setEroare(EroareRFID::InitializareEsuata);
    }

    return versiune;
}

/*
    - Va memora un nou card;
*/
uint8_t Cititor_RFID::stocareCard()
{
    // Structura care va contine toate datele noului card autorizat;
    DateCardRFID dateCard = {};

    // Structura pentru recuperarea configuratiei RFID existente;
    DateCardRFID dateCardVechi = {};

    // Buffer pentru verificarea datelor scrise pe card;
    uint8_t dateVerificare[RFID_CREDENTIAL_SIZE] = {0};

    // Buffer pentru verificarea UID-ului dupa resetarea sesiunii;
    uint8_t uidVerificare[RFID_UID_SIZE] = {0};

    // Initial incercam autentificarea cu cheia implicita;
    const uint8_t *cheieCurenta = KeyA_Default;

    /*
        - ETAPA 1:
        - Detectam si selectam cardul MIFARE Classic 1K;
        - Memoram UID-ul direct in structura dateCard;
    */
    if (!selecteazaCard1K(dateCard.uid))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - ETAPA 2:
        - Incercam autentificarea sectorului 1 utilizand
          cheia implicita MIFARE Classic;

        - Daca autentificarea esueaza, incercam recuperarea
          cheii existente din memoria Flash;
    */
    if (!autentificaBlocKeyA(BlocCredential, cheieCurenta, dateCard.uid))
    {
        // Retinem eroarea primei incercari de autentificare;
        EroareRFID eroareInitiala = getUltimaEroare();

        // Nu continuam daca a aparut o eroare de comunicatie SPI;
        if (eroareInitiala == EroareRFID::EroareSPI)
        {
            return inchideSesiuneCuEroare(eroareInitiala);
        }

        // Resetam sesiunea dupa autentificarea esuata;
        if (!resetareSesiuneRFID())
        {
            return 0;
        }

        // Verificam daca exista o configuratie RFID in Flash;
        if (memorieRFID.paginaEsteGoala())
        {
            setEroare(EroareRFID::AutentificareEsuata);
            return 0;
        }

        // Recuperam configuratia cardului inregistrat anterior;
        if (!memorieRFID.incarcaDateCard(dateCardVechi))
        {
            setEroare(EroareRFID::EroareFlash);
            return 0;
        }

        /*
            - Verificam daca UID-ul cardului prezentat coincide
              cu UID-ul cardului inregistrat anterior;

            - Evitam utilizarea cheii memorate pentru un card diferit;
        */
        if (std::memcmp(dateCard.uid, dateCardVechi.uid,
                        RFID_UID_SIZE) != 0)
        {
            setEroare(EroareRFID::CardNeautorizat);
            return 0;
        }

        // Detectam si selectam din nou cardul;
        if (!selecteazaCard1K(uidVerificare))
        {
            return inchideSesiuneCuEroare(getUltimaEroare());
        }

        // Verificam daca utilizatorul nu a schimbat cardul;
        if (std::memcmp(dateCard.uid, uidVerificare,
                        RFID_UID_SIZE) != 0)
        {
            return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);
        }

        // Utilizam cheia recuperata din memoria Flash;
        cheieCurenta = dateCardVechi.keyA;

        /*
            - Incercam din nou autentificarea sectorului 1;
            - Daca esueaza si aceasta autentificare,
              oprim procedura de inregistrare;
        */
        if (!autentificaBlocKeyA(BlocCredential, cheieCurenta,
                                 dateCard.uid))
        {
            return inchideSesiuneCuEroare(getUltimaEroare());
        }
    }

    /*
        - ETAPA 3:
        - Generam noua cheie Key A de 6 octeti;
        - Generam credential de 16 octeti;
        - Ambele operatii sunt gestionate de Memorie_RFID;
    */
    if (!memorieRFID.genereazaDateCard(dateCard))
    {
        return inchideSesiuneCuEroare(EroareRFID::EroareFlash);
    }

    /*
        - ETAPA 4:
        - Daca exista o configuratie anterioara,
          verificam integritatea acesteia inainte de stergere;
        - Pregatim pagina Flash pentru noua configuratie;
    */
    if (!memorieRFID.paginaEsteGoala())
    {
        // Verificam configuratia existenta inainte de stergere;
        if (!memorieRFID.incarcaDateCard(dateCardVechi))
        {
            return inchideSesiuneCuEroare(EroareRFID::EroareFlash);
        }

        // Stergem exclusiv pagina rezervata RFID;
        if (!memorieRFID.stergePaginaRez_RFID())
        {
            return inchideSesiuneCuEroare(EroareRFID::EroareFlash);
        }
    }

    /*
        - ETAPA 5:
        - Salvam noua configuratie in memoria Flash;
        - Salvarea se realizeaza inaintea modificarii Key A;
    */
    if (!memorieRFID.salveazaDateCard(dateCard))
    {
        return inchideSesiuneCuEroare(EroareRFID::EroareFlash);
    }

    /*
        - ETAPA 6:
        - Scriem credential in blocul 4 din sectorul 1;
        - Sesiunea Crypto1 este activa cu cheia curenta;
    */
    if (!scrieBloc(BlocCredential, dateCard.credential))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    // Recitim blocul pentru verificarea scrierii;
    if (!citesteBloc(BlocCredential, dateVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - Comparam cei 16 octeti generati cu cei cititi de pe card;
        - memcmp() returneaza 0 daca bufferele sunt identice;
    */
    if (std::memcmp(dateCard.credential, dateVerificare,
                    RFID_CREDENTIAL_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::EroareScriere);
    }

    /*
        - ETAPA 7:
        - Inchidem sesiunea Crypto1 curenta;
        - Pregatim o noua selectie pentru modificarea Key A;
    */
    if (!resetareSesiuneRFID())
    {
        return 0;
    }

    // Detectam si selectam din nou cardul;
    if (!selecteazaCard1K(uidVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    // Verificam daca utilizatorul nu a schimbat cardul;
    if (std::memcmp(dateCard.uid, uidVerificare,
                    RFID_UID_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);
    }

    /*
        - ETAPA 8:
        - Inlocuim cheia curenta a sectorului 1 cu noua
          cheie generata de microcontroler;

        - cheieCurenta poate reprezenta cheia implicita
          sau cheia recuperata anterior din Flash;
    */
    if (!modificaKeyA(SectorRFID, dateCard.uid,
                      cheieCurenta, dateCard.keyA))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - ETAPA 9:
        - Resetam sesiunea pentru a verifica functionarea
          noii chei Key A intr-o sesiune Crypto1 independenta;
    */
    if (!resetareSesiuneRFID())
    {
        return 0;
    }

    // Detectam si selectam din nou cardul;
    if (!selecteazaCard1K(uidVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    // Verificam din nou identitatea cardului;
    if (std::memcmp(dateCard.uid, uidVerificare,
                    RFID_UID_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);
    }

    // Autentificam sectorul 1 folosind noua cheie Key A;
    if (!autentificaBlocKeyA(BlocCredential, dateCard.keyA,
                             dateCard.uid))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    // Recitim credential folosind noua sesiune Crypto1;
    if (!citesteBloc(BlocCredential, dateVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    // Verificam integritatea datelor de autentificare;
    if (std::memcmp(dateCard.credential, dateVerificare,
                    RFID_CREDENTIAL_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::EroareCitire);
    }

    /*
        - ETAPA 10:
        - Inchidem sesiunea RFID;
        - Cardul a fost configurat, autentificat si verificat;
    */
    if (!resetareSesiuneRFID())
    {
        return 0;
    }

    // Inregistrarea cardului a fost realizata cu succes;
    setEroare(EroareRFID::NicioEroare);

    return 1;
}

/*
    - Va citi cartela RFID, apoi va compara credentialul de pe cartela cu cel stocat in memoria Flash;
*/
uint8_t Cititor_RFID::verificaCard()
{
    // Structura pentru incarcarea datelor cardului autorizat din Flash;
    DateCardRFID dateCard = {};

    // Buffer pentru UID-ul cardului prezentat cititorului;
    uint8_t uidVerificare[RFID_UID_SIZE] = {0};

    // Buffer pentru credential citit din blocul 4;
    uint8_t dateVerificare[RFID_CREDENTIAL_SIZE] = {0};

    /*
        - ETAPA 1:
        - Incarcam configuratia RFID din memoria Flash;
        - Metoda incarcaDateCard() verifica intern semnatura,
          versiunea structurii si integritatea datelor prin CRC32;
    */
    if (!memorieRFID.incarcaDateCard(dateCard))
    {
        setEroare(EroareRFID::EroareFlash);
        return 0;
    }

    /*
        - ETAPA 2:
        - Detectam si selectam cardul MIFARE Classic 1K;
        - Memoram UID-ul cardului prezentat cititorului;
    */
    if (!selecteazaCard1K(uidVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - ETAPA 3:
        - Comparam UID-ul cardului prezentat cu UID-ul
          cardului autorizat memorat in Flash;
        - Daca UID-urile difera, oprim procedura de autentificare;
    */
    if (std::memcmp(dateCard.uid, uidVerificare, RFID_UID_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);
    }

    /*
        - ETAPA 4:
        - Autentificam sectorul 1 folosind cheia Key A
          generata la inregistrarea cardului;
        - MFRC522 realizeaza autentificarea Crypto1;
    */
    if (!autentificaBlocKeyA(BlocCredential, dateCard.keyA, uidVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - ETAPA 5:
        - Citim cei 16 octeti din blocul 4 al sectorului 1;
        - Citirea se realizeaza in cadrul sesiunii Crypto1;
    */
    if (!citesteBloc(BlocCredential, dateVerificare))
    {
        return inchideSesiuneCuEroare(getUltimaEroare());
    }

    /*
        - ETAPA 6:
        - Comparam credential citit de pe card cu cel
          memorat in memoria Flash a microcontrolerului;
        - Toti cei 16 octeti trebuie sa fie identici;
    */
    if (std::memcmp(dateCard.credential, dateVerificare, RFID_CREDENTIAL_SIZE) != 0)
    {
        return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);
    }

    /*
        - ETAPA 7:
        - Inchidem sesiunea Crypto1;
        - Pregatim cititorul pentru urmatoarea utilizare;
    */
    if (!resetareSesiuneRFID())
    {
        return 0;
    }

    // Toate verificarile au fost realizate cu succes;
    setEroare(EroareRFID::NicioEroare);

    // Card autorizat, seiful poate fi deschis;
    return 1;
}

// Inversul personalizarii facute de stocareCard(). Nu modificam UID-ul,
// celelalte blocuri de date, Key B, drepturile de acces sau memoria STM32.
uint8_t Cititor_RFID::resetareCard()
{
    DateCardRFID card = {};
    if (!memorieRFID.incarcaDateCard(card))
    {
        setEroare(EroareRFID::EroareFlash);
        return 0;
    }

    // Dupa fiecare repornire a campului RF, verificam din nou identitatea
    // cardului inainte de a continua cu urmatoarea etapa.
    const auto selecteazaCardSalvat = [this, &card]() -> bool
    {
        uint8_t uid[RFID_UID_SIZE] = {};

        if (!selecteazaCard1K(uid))
            return false;

        if (std::memcmp(uid, card.uid, sizeof(uid)) != 0)
        {
            setEroare(EroareRFID::CardNeautorizat);
            return false;
        }

        return true;
    };

    uint8_t date[RFID_CREDENTIAL_SIZE] = {};
    const uint8_t blocGol[RFID_CREDENTIAL_SIZE] = {};

    if (!selecteazaCardSalvat() ||
        !autentificaBlocKeyA(BlocCredential, card.keyA, card.uid) ||
        !citesteBloc(BlocCredential, date))
        return inchideSesiuneCuEroare(getUltimaEroare());

    // Daca s-a intrerupt operatia dupa golirea blocului 4, putem relua
    // cu aceeasi cheie din Flash. Nu suprascriem alte date necunoscute.
    const bool dejaGol = std::memcmp(date, blocGol, sizeof(date)) == 0;

    if (!dejaGol && std::memcmp(date, card.credential, sizeof(date)) != 0)
        return inchideSesiuneCuEroare(EroareRFID::CardNeautorizat);

    // Verificam compatibilitatea trailerului INAINTE de prima scriere.
    uint8_t trailer[16] = {};

    if (!citesteBloc(SectorRFID * 4 + 3, trailer))
        return inchideSesiuneCuEroare(getUltimaEroare());

    if (!areAccesTransport(trailer))
        return inchideSesiuneCuEroare(EroareRFID::OperatieNeimplementata);

    // Stergem si recitim credentialul cat timp sectorul are inca cheia seifului.
    if (!dejaGol)
    {
        if (!scrieBloc(BlocCredential, blocGol) || !citesteBloc(BlocCredential, date))
            return inchideSesiuneCuEroare(getUltimaEroare());

        if (std::memcmp(date, blocGol, sizeof(date)) != 0)
            return inchideSesiuneCuEroare(EroareRFID::EroareScriere);
    }

    // modificaKeyA autentifica din nou sectorul si pastreaza restul trailerului.
    if (!resetareSesiuneRFID())
        return 0;

    if (!selecteazaCardSalvat() || !modificaKeyA(SectorRFID, card.uid, card.keyA, KeyA_Default))
        return inchideSesiuneCuEroare(getUltimaEroare());

    // Confirmarea scrierii nu este suficienta. Verificam accesul cu cheia
    // implicita intr-o sesiune noua si recitim cei 16 octeti din blocul 4.
    if (!resetareSesiuneRFID())
        return 0;

    if (!selecteazaCardSalvat() ||
        !autentificaBlocKeyA(BlocCredential, KeyA_Default, card.uid) ||
        !citesteBloc(BlocCredential, date))
        return inchideSesiuneCuEroare(getUltimaEroare());

    if (std::memcmp(date, blocGol, sizeof(date)) != 0)
        return inchideSesiuneCuEroare(EroareRFID::EroareScriere);

    if (!resetareSesiuneRFID())
        return 0;
        
    setEroare(EroareRFID::NicioEroare);
    return 1;
}

// Seteaza eroarea;
void Cititor_RFID::setEroare(EroareRFID eroare)
{
    ultimaEroare = eroare;
}

// TODO
void Cititor_RFID::handleEroare()
{

    switch (ultimaEroare)
    {
    
        case EroareRFID::InitializareEsuata:
            // Resetare MFRC522 si initializare din nou;
            break;

        case EroareRFID::CardAbsent:
            // Nu este o eroare, va reseta instanta de detectie card, adica toata autentificarea/introducerea
            break;
        
        case EroareRFID::EroareCitire:
            // Reluare operatiune;
            break;

        case EroareRFID::EroareScriere:
            // Reluare operatiune;
            break;
        
        case EroareRFID::EroareFlash:
            // Reincercare prin reset;
            break;

        case EroareRFID::EroareSPI:
        case EroareRFID::Timeout:
            // TODO: Recuperare comunicatie SPI.
            break;

        case EroareRFID::AutentificareEsuata:
        case EroareRFID::CardNeautorizat:
            // Accesul ramane blocat.
            break;

        default:
            // default;
            break;
    }
}

/*
 - Verifica scrierea si citirea registrului 0x2D ca si test;
 - Returneaza:
    -> 1 - Valorile scrise au fost citite corect.
    -> 0 - Testul a esuat.
*/
uint8_t Cititor_RFID::testComunicareSPI()
{

    const uint8_t registruTest = TReloadRegL;

    uint8_t val_In = 0; // valoarea initiala
    uint8_t val_Rd = 0; // valoarea citita

    // Salvam continutul initial al registrului;
    if (!citireRegistru(registruTest, val_In))
        return 0;
    // Scriem 0x55 si verificam citirea;
    bool succes = scriereRegistru(registruTest, SPI_TestPattern1) && citireRegistru(registruTest, val_Rd) && (val_Rd == SPI_TestPattern1);

    // Daca prima verificare a reusit, testam 0xAA;
    if (succes)
    {
        succes = scriereRegistru(registruTest, SPI_TestPattern2) && citireRegistru(registruTest, val_Rd) && (val_Rd == SPI_TestPattern2);
    }

    // Restauram valoarea initiala a registrului;
    bool restaurat = scriereRegistru(registruTest, val_In);

    if (!succes || !restaurat)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
 - Conform datasheet NXP, pagina 50, registrul TxControlReg are adresa 0x14.
 - Aici avem 2 biti:
    b0 -> Tx1RFEn , activeaza driverul antenei TX1
    b1 -> Tx2RFEn , activeaza driverul antenei TX2
 - Pentru activarea antenei(completa), ambii biti trebuie sa fie 1, doar acesti biti din registru;
*/
bool Cititor_RFID::activareAntena()
{

    const uint8_t registruTxControl = TxControlReg;
    const uint8_t mascaActivareRF = RFEnable;

    uint8_t valoareRegistru = 0;

    // Citim configuratia actuala a antenei;
    if (!citireRegistru(registruTxControl, valoareRegistru))
    {
        return false;
    }

    // Verificam daca driverele sunt deja active;
    if ((valoareRegistru & mascaActivareRF) != mascaActivareRF)
    {
        // Setam biti b0 si b1 folosind operatia OR; ceilalti biti raman neschimbati;
        /*
            Inainte:   1000 0000   (0x80)
            Masca:     0000 0011   (0x03)
                       ---------
            Rezultat:  1000 0011   (0x83), sa facut efectiv operatia SAU pe biti;
        */
        valoareRegistru |= mascaActivareRF;
        // Scriem noua configuratie in MFRC522;
        if (!scriereRegistru(registruTxControl, valoareRegistru))
        {
            return false;
        }
    }

    // Recitim registrul pentru configurare;
    if (!citireRegistru(registruTxControl, valoareRegistru))
    {
        return false;
    }

    // Verificam daca TX1 si TX2 sunt activate;
    if ((valoareRegistru & mascaActivareRF) != mascaActivareRF)
    {
        setEroare(EroareRFID::InitializareEsuata);
        return false;
    }

    return true;
}

/*

 REQA solicită răspunsul unui card ISO/IEC 14443 Type A aflat în câmpul antenei.
 REQA = 0x26, transmis pe 7 biți, cardul RFID răspunde prin ATQA, care conține 2 octeți.
 - Detecteaza un card ISO14443A prin comanda REQA.
 - Foloseste FIFO-ul si motorul Transceive al MFRC522.
 - *Nu folosim pinul IRQ, ci verificam ComIrqReg.
 - Toate registrele sunt incarcate cu comenzi conform datasheet, pagina 70, tabelul 149;

*/
uint8_t Cititor_RFID::detecteazaCard(uint8_t atqa[2])
{

    // Initializam bufferul de raspuns;
    atqa[0] = 0; // oct 1
    atqa[1] = 0; // oct 2

    
    //  Pregatirea transmisiei conform cu datasheetul MFRC522, reg_init:
    if (!scriereRegistru(CommandReg, PCD_Idle)       ||  // state Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll) ||  // Stergem IRQ vechi
        !scriereRegistru(FIFOLevelReg, FlushBuffer)  ||  // Golim FIFO
        !scriereRegistru(FIFODataReg, PICC_REQA)     ||  // REQA
        !scriereRegistru(BitFramingReg, Tx7Bits)     ||  // Transmitem 7 biti
        !scriereRegistru(CommandReg, PCD_Transceive) ||  // state Transceive(0x0C)              | comanda 0x0C si bitul StartSend,
        !scriereRegistru(BitFramingReg, StartSend7Bits)) // Incepem trimiterea(bitul StartSend) | pentru a porni transmisia radio;
    {
        return 0;
    }
                                          
    /*
     - REQA intreaba daca exista un card in camp. Lipsa unui raspuns este
       frecventa, de aceea folosim limita scurta REQA_TimeoutMs.
     - ComIrqReg:
        -> bit 5 = RxIRq (raspuns receptionat)
        -> bit 1 = ErrIRq (eroare)
        -> bit 0 = TimerIRq (timeout hardware)
    */
    uint8_t irq = 0;
    bool raspunsPrimit = false;
    bool comunicatieOK = true;

    uint32_t timpStart = HAL_GetTick(); // ne intoarce timpul curent in ms;

    while ((HAL_GetTick() - timpStart) < REQA_TimeoutMs)
    {
        // nu sa putu citi registrul irq;
        if (!citireRegistru(ComIrqReg, irq))
        {
            comunicatieOK = false;
            break;
        }

        // sa primit raspunsul;
        if (irq & RxIRq)
        {
            raspunsPrimit = true;
            break;
        }

        // intrerupere / fail;
        if (irq & ComIrq_ErrorOrTimer)
        {
            break;
        }
    }

    // Oprim mai intai transmisia si revenim la Idle;
    if (!scriereRegistru(BitFramingReg, Tx7Bits) || !scriereRegistru(CommandReg, PCD_Idle))
    {
        return 0;
    }

    if (!comunicatieOK)
        return 0;
    if (!raspunsPrimit)
    {
        if (irq & ErrIRq)
            setEroare(EroareRFID::EroareCitire);
        else
            setEroare(EroareRFID::CardAbsent);
        return 0;
    }

    // Verificam erorile si lungimea raspunsului;
    uint8_t erori = 0;
    uint8_t nrOcteti = 0;
    uint8_t control = 0;

    if (!citireRegistru(ErrorReg, erori) || !citireRegistru(FIFOLevelReg, nrOcteti) || !citireRegistru(ControlReg, control))
    {
        return 0;
    }

    /*
     - ATQA trebuie sa aiba exact 16 biti:
       -> 2 octeti in FIFO
       -> 0 biti suplimentari in ultimul octet.
     - 0xDF verifica toate erorile in afara de reserved;
    */
    if ((erori & Error_All) != 0 || nrOcteti != 2 || (control & RxLastBitsMask) != 0)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Citim cei doi octeti ATQA din FIFO;
    if (!citireRegistru(FIFODataReg, atqa[0]) || !citireRegistru(FIFODataReg, atqa[1]))
    {
        return 0;
    }

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
  - Citeste identificatorul cardului la Cascade Level 1.
  - Se apeleaza dupa ce cardul a raspuns la REQA.
*/
uint8_t Cititor_RFID::citesteUID_CL1(uint8_t uidCL1[5])
{

    if (uidCL1 == nullptr)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Golim bufferul uidCL1 furnizat;
    for (uint8_t i = 0; i < 5; i++)
    {
        uidCL1[i] = 0;
    }

    // Pregatim MFRC522 pentru anticollision:
    if (!scriereRegistru(CommandReg, PCD_Idle)           ||     // Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll)     ||     // Sterge IRQ
        !scriereRegistru(FIFOLevelReg, FlushBuffer)      ||     // Goleste FIFO
        !scriereRegistru(CollReg, ValuesAfterColl)       ||     // CollReg
        !scriereRegistru(FIFODataReg, PICC_SEL_CL1)      ||     // SEL_CL1
        !scriereRegistru(FIFODataReg, NVB_Anticollision) ||     // NVB
        !scriereRegistru(BitFramingReg, TxFullByte)      ||     // 8 biti, 1 octet
        !scriereRegistru(CommandReg, PCD_Transceive)     ||     // Transceive
        !scriereRegistru(BitFramingReg, StartSend))             // StartSend
    {
        return 0;
    }

    // Asteptam raspunsul cardului;
    // Folosim polling pe ComIrqReg pentru anticollision;
    uint8_t irq = 0;
    uint32_t timpStart = HAL_GetTick();

    while ((HAL_GetTick() - timpStart) < RFID_TimeoutMs)
    {
        if (!citireRegistru(ComIrqReg, irq))
        {
            // Oprim comanda in cazul erorri SPI;
            scriereRegistru(BitFramingReg, TxFullByte);
            scriereRegistru(CommandReg, PCD_Idle);
            return 0;
        }

        // RxIRq, ErrIRq sau TimerIRq;
        if (irq & ComIrq_TransceiveEvents)
            break;
    }
    // Oprim transmisia si revenim la Idle;
    if (!scriereRegistru(BitFramingReg, TxFullByte) || !scriereRegistru(CommandReg, PCD_Idle))
    {
        return 0;
    }

    // Verificam daca am primit raspuns;
    if ((irq & RxIRq) == 0)
    {
        if (irq & ErrIRq)
            setEroare(EroareRFID::EroareCitire);
        else
            setEroare(EroareRFID::Timeout);

        return 0;
    }

    // Citim registrele de stare ale raspunsului;
    uint8_t erori = 0;
    uint8_t lungime = 0;
    uint8_t control = 0;

    // conform NXP datasheet
    if (!citireRegistru(ErrorReg, erori) || !citireRegistru(FIFOLevelReg, lungime) || !citireRegistru(ControlReg, control))
    {
        return 0;
    }

    /*
      Verificam:
       - Sa nu existe erori de protocol/coliziune.
       - Sa avem exact 5 octeti.
       - Ultimul octet sa contina 8 biti valizi.
       0xDF verifica toate erorile BufferOvlf, ColErr, ParityErr, ProtocolErr, nu este
       verificat reserved, masca bitilor se gaseste la pagina 42;
    */

    // in conform cu datasheetul, RxLastBitsMask izoleaza exact ultimi trei biti din control, care ei trebuie sa fie zero;
    if ((erori & Error_All) != 0 || lungime != 5 || (control & RxLastBitsMask) != 0)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Citim cei 5 octeti din FIFO;
    for (uint8_t i = 0; i < 5; i++)
    {
        if (!citireRegistru(FIFODataReg, uidCL1[i]))
            return 0;
    }

    /*
      - Verificam BCC;
      - In conformitate cu datasheetul, operatia XOR intre primii 4 octeti trebuie sa fie egal cu al cincilea octet;
    */
    uint8_t bcc = uidCL1[0] ^ uidCL1[1] ^ uidCL1[2] ^ uidCL1[3];

    if (bcc != uidCL1[4])
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
  - Calculeaza CRC_A folosind hardware-ul MFRC522;
*/
bool Cititor_RFID::calculeazaCRC_A(const uint8_t *date, uint8_t lungime, uint8_t crc[2])
{

    // Verificam argumentele si capacitatea FIFO;
    if (date == nullptr || crc == nullptr || lungime == 0 || lungime > FIFO_Capacity)
    {
        setEroare(EroareRFID::EroareCitire);
        return false;
    }

    // Citim configuratia actuala a registrului ModeReg;
    uint8_t mode = 0;

    if (!citireRegistru(ModeReg, mode))
        return false;

    /*
     - Bitii 1:0 = 01 selecteaza valoarea initiala;
     - CRC = 0x6363, folosita pentru CRC_A;
     - Pastram ceilalti biti nemodificati
    */
    mode = (mode & ClearCRCPreset) | CRCPreset_6363;

    if (!scriereRegistru(ModeReg, mode)        ||              
        !scriereRegistru(CommandReg, PCD_Idle) ||    // Idle
        !scriereRegistru(DivIrqReg, CRCIRq)    ||    // Stergem CRCIRq
        !scriereRegistru(FIFOLevelReg, FlushBuffer)) // Golim FIFO
    {
        return false;
    }

    // Introducem datele in FIFO-ul MFRC522;
    for (uint8_t i = 0; i < lungime; i++)
    {
        if (!scriereRegistru(FIFODataReg, date[i]))
            return false;
    }

    // Pornim coprocesorul CRC prin: CalcCRC = 0x03;
    if (!scriereRegistru(CommandReg, PCD_CalcCRC))
        return false;

    uint8_t irq = 0;
    bool calculTerminat = false;
    uint32_t timpStart = HAL_GetTick();

    // Asteptam finalizarea calculului in coprocesor;
    while ((HAL_GetTick() - timpStart) < CRC_TimeoutMs)
    {
        if (!citireRegistru(DivIrqReg, irq))
        {
            scriereRegistru(CommandReg, PCD_Idle);
            return false;
        }

        // Bitul 2 (CRCIRq) indica finalizarea calculului;
        if ((irq & CRCIRq) != 0)
        {
            calculTerminat = true;
            break;
        }
    }

    // Incheiem comanda CalcCRC;
    if (!scriereRegistru(CommandReg, PCD_Idle))
        return false;

    if (!calculTerminat)
    {
        setEroare(EroareRFID::Timeout);
        return false;
    }

    // Citim rezultatul: mai intai LSB, apoi MSB;
    if (!citireRegistru(CRCResultRegL, crc[0]) || !citireRegistru(CRCResultRegH, crc[1]))
    {
        return false;
    }

    setEroare(EroareRFID::NicioEroare);
    return true;
}

/*
 - Comanda SELECT transmite 0x93, 0x70, cei 5 octeți UID CL1 + BCC și cei 2 octeți CRC_A.
 - Cardul răspunde cu 3 octeți: SAK + CRC_L + CRC_H.
 - Pentru un MIFARE Classic 1K cu UID complet după CL1, ne așteptăm la SAK = 0x08, conform datasheet-ului NXP.
             *SAK intors poate fi si diferit, chiar mai mare, 24/32/64, astfel este necesar CL2*
*/
uint8_t Cititor_RFID::selecteazaCard_CL1(const uint8_t uidCL1[5], uint8_t &sak)
{
    sak = 0;
    if (uidCL1 == nullptr)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Pregatim comanda SELECT CL1: 93 70 UID0 UID1 UID2 UID3 BCC.
    uint8_t comanda[9] = {PICC_SEL_CL1, NVB_Select};

    for (uint8_t i = 0; i < 5; i++)
    {
        comanda[i + 2] = uidCL1[i]; // completeaza de la bitul 3 in colo etc..;
    }
    // Calculam CRC_A pentru primii 7 octeti;
    if (!calculeazaCRC_A(comanda, 7, &comanda[7]))
        return 0;
    // Oprim comanda precedenta si pregatim FIFO;
    if (!scriereRegistru(CommandReg, PCD_Idle)       ||  // Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll) ||  // Stergem IRQ
        !scriereRegistru(FIFOLevelReg, FlushBuffer)  ||  // Golim FIFO
        !scriereRegistru(BitFramingReg, TxFullByte))     // Transmisie pe octeti intregi;
    {
        return 0;
    }

    // Introducem toti cei 9 octeti in FIFO;
    for (uint8_t i = 0; i < 9; i++)
    {
        if (!scriereRegistru(FIFODataReg, comanda[i]))
        {
            return 0;
        }
    }

    // Pornim transmisia si receptia;
    if (!scriereRegistru(CommandReg, PCD_Transceive) || !scriereRegistru(BitFramingReg, StartSend)) // in ordine Transceive, StartSend(1)
    {
        return 0;
    }

    uint8_t irq = 0;
    uint32_t timpStart = HAL_GetTick();

    // Asteptam raspunsul cardului;
    while ((HAL_GetTick() - timpStart) < RFID_TimeoutMs)
    {
        if (!citireRegistru(ComIrqReg, irq))
            return 0;
        // RxIRq, ErrIRq sau TimerIRq;
        if ((irq & ComIrq_TransceiveEvents) != 0)
            break;
    }

    // Citim starea inainte de a termina comanda;
    uint8_t erori = 0;
    uint8_t lungime = 0;
    uint8_t control = 0;
    if (!citireRegistru(ErrorReg, erori) || !citireRegistru(FIFOLevelReg, lungime) || !citireRegistru(ControlReg, control))
    {
        return 0;
    }

    // Oprim StartSend si comanda Transceive;
    if (!scriereRegistru(BitFramingReg, TxFullByte) || !scriereRegistru(CommandReg, PCD_Idle))
    {
        return 0;
    }

    // Verificam daca am primit un raspuns.
    if ((irq & RxIRq) == 0)
    {
        setEroare(EroareRFID::Timeout);
        return 0;
    }

    /*
      - 0xDF(Error_All) verifica toate erorile definite din ErrorReg, fara bitul reserved.
      - SAK trebuie sa contina exact 3 octeti: SAK + CRC_L + CRC_H.
     */
    if ((erori & Error_All) != 0 || lungime != 3 || (control & RxLastBitsMask) != 0)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Citim cei 3 octeti primiti;
    uint8_t raspuns[3] = {0};

    for (uint8_t i = 0; i < 3; i++)
    {
        if (!citireRegistru(FIFODataReg, raspuns[i]))
        {
            return 0;
        }
    }
    // Verificam CRC_A al octetului SAK;
    uint8_t crcCalculat[2] = {0};

    if (!calculeazaCRC_A(raspuns, 1, crcCalculat))
        return 0;
    if (crcCalculat[0] != raspuns[1] || crcCalculat[1] != raspuns[2])
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Raspunsul SELECT este valid;
    sak = raspuns[0];

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*  Conform datasheet-ului NXP, comanda MFAuthent = 0x0E primește în FIFO exact 12 octeți:
 // [0x60] [0x04] [FF FF FF FF FF FF] [55 88 F0 06]
 // ---  │ ---     │ ----------         │ ----------------              │
 // Key A   Bloc     Cheia A          UID (4 octeti)


    - 0x60 înseamnă autentificare cu Key A, iar 0x61 cu Key B conform datasheet;
    - Cheia [EXEMPLU] FF FF FF FF FF FF este cheia implicită întâlnită pe multe carduri MIFARE Classic nepersonalizate.
    - Nu este garantat că toate cardurile goale o folosesc.
*/
uint8_t Cititor_RFID::autentificaBlocKeyA(uint8_t bloc, const uint8_t cheie[6], const uint8_t uid[4])
{
    if (cheie == nullptr || uid == nullptr)
    {
        setEroare(EroareRFID::AutentificareEsuata);
        return 0;
    }

    // 12 octeti necesari pentru MFAuthent;
    uint8_t date[12] = {PICC_MF_AUTH_KEY_A, bloc};

    // Copiem cheia de 6 octeti.
    for (uint8_t i = 0; i < 6; i++)
        date[i + 2] = cheie[i];

    // Copiem cei 4 octeti UID.
    for (uint8_t i = 0; i < 4; i++)
        date[i + 8] = uid[i];

    // Pregatim MFRC522 pentru autentificare;
    if (!scriereRegistru(CommandReg, PCD_Idle) ||       // Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll) || // Sterge IRQ
        !scriereRegistru(FIFOLevelReg, FlushBuffer))    // Golim FIFO
        return 0;

    // Scriem in FIFO cei 12 octeti.
    for (uint8_t i = 0; i < 12; i++)
    {
        if (!scriereRegistru(FIFODataReg, date[i]))
            return 0;
    }

    // Pornim autentificarea hardware Crypto1;
    if (!scriereRegistru(CommandReg, PCD_MFAuthent))
        return 0;

    uint8_t irq = 0;
    uint32_t timpStart = HAL_GetTick();

    // Asteptam finalizarea autentificarii;
    while ((HAL_GetTick() - timpStart) < RFID_TimeoutMs)
    {
        if (!citireRegistru(ComIrqReg, irq))
        {
            scriereRegistru(CommandReg, PCD_Idle);
            return 0;
        }

        // IdleIRq, ErrIRq sau TimerIRq;
        if ((irq & ComIrq_AuthenticationEvents) != 0)
            break;
    }

    // Oprim comanda daca nu s-a terminat deja;
    if (!scriereRegistru(CommandReg, PCD_Idle))
        return 0;

    uint8_t status2 = 0;
    uint8_t erori = 0;

    if (!citireRegistru(Status2Reg, status2) || !citireRegistru(ErrorReg, erori))
        return 0;

    /*
     - Bitul 3 din Status2Reg este MFCrypto1 On;
     - Acesta devine 1 dupa autentificarea reusita;
    */
    if ((status2 & MFCrypto1On) == 0 || (erori & Error_All) != 0)
    {
        setEroare(EroareRFID::AutentificareEsuata);
        return 0;
    }

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
    Oprim sesiunea din cititor si intrerupem campul care alimenteaza cardul.
    Cele doua asteptari au roluri diferite. Prima permite resetarea cardului,
    iar a doua ii da timp sa porneasca inainte de urmatoarea comanda REQA.
    Metoda revine dupa ambele etape sau la prima eroare de comunicatie.
*/
bool Cititor_RFID::resetareSesiuneRFID()
{

    uint8_t status2 = 0;
    uint8_t txControl = 0;

    // Oprim orice comanda activa;
    if (!scriereRegistru(CommandReg, PCD_Idle))
        return false;

    // Citim Status2Reg;
    if (!citireRegistru(Status2Reg, status2))
        return false;

    // Dezactivam Crypto1 prin stergerea bitului 3;
    status2 &= ClearCrypto1;

    if (!scriereRegistru(Status2Reg, status2))
        return false;

    // Citim registrul de control al antenei;
    if (!citireRegistru(TxControlReg, txControl))
        return false;

    // Dezactivam TX1 si TX2, stergand bitii 0 si 1;
    txControl &= RFDisableMask;

    if (!scriereRegistru(TxControlReg, txControl))
        return false;

    // Permitem descarcarea si resetarea cardului.
    scheduler_wait_ms(RF_ResetDelayMs);

    // Reactivam antena folosind metoda existenta;
    if (!activareAntena())
        return false;

    // Asteptam stabilizarea campului RF;
    scheduler_wait_ms(RF_ResetDelayMs);

    return true;
}

uint8_t Cititor_RFID::citesteBloc(uint8_t bloc, uint8_t date[16])
{
    // Verificam argumentele pentru MIFARE Classic 1K;
    if (date == nullptr || bloc > 63)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Verificam daca sesiunea Crypto1 este activa;
    uint8_t status2 = 0;

    if (!citireRegistru(Status2Reg, status2))
        return 0;

    if ((status2 & MFCrypto1On) == 0)
    {
        setEroare(EroareRFID::AutentificareEsuata);
        return 0;
    }

    // Construim comanda READ: 0x30 + bloc + CRC_A;
    uint8_t comanda[4] = {PICC_MF_READ, bloc, 0, 0};

    // Calculam CRC_A pentru primii doi octeti;
    if (!calculeazaCRC_A(comanda, 2, &comanda[2]))
        return 0;

    // Pregatim registrele MFRC522 pentru transmisie;
    if (!scriereRegistru(CommandReg, PCD_Idle) ||       // Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll) || // Sterge IRQ
        !scriereRegistru(FIFOLevelReg, FlushBuffer) ||  // Golim FIFO
        !scriereRegistru(BitFramingReg, TxFullByte))    // Octeti intregi
    {
        return 0;
    }

    // Introducem comanda READ in FIFO;
    for (uint8_t i = 0; i < 4; i++)
    {
        if (!scriereRegistru(FIFODataReg, comanda[i]))
        {
            return 0;
        }
    }

    // Pornim transmisia catre card;
    if (!scriereRegistru(CommandReg, PCD_Transceive) || 
        !scriereRegistru(BitFramingReg, StartSend))     
    {
        return 0;
    }

    // Asteptam raspunsul cardului;
    uint8_t irq = 0;
    uint32_t timpStart = HAL_GetTick();

    while ((HAL_GetTick() - timpStart) < RFID_TimeoutMs)
    {
        if (!citireRegistru(ComIrqReg, irq))
            return 0;

        // RxIRq, ErrIRq sau TimerIRq.
        if ((irq & ComIrq_TransceiveEvents) != 0)
            break;
    }

    // Citim informatiile despre raspuns;
    uint8_t erori = 0;
    uint8_t lungime = 0;
    uint8_t control = 0;

    if (!citireRegistru(ErrorReg, erori)       ||
        !citireRegistru(FIFOLevelReg, lungime) ||
        !citireRegistru(ControlReg, control))
    {
        return 0;
    }

    // Incheiem comanda Transceive;
    if (!scriereRegistru(BitFramingReg, TxFullByte) || !scriereRegistru(CommandReg, PCD_Idle))
    {
        return 0;
    }

    // Verificam eventualele erori ale cititorului;
    if ((erori & Error_All) != 0)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Verificam daca am primit raspuns;
    if ((irq & RxIRq) == 0)
    {
        setEroare(EroareRFID::Timeout);
        return 0;
    }

    /*
     - Raspunsul trebuie sa contina 18 octeti:
       16 octeti de date + 2 octeti CRC_A;
    */
    if (lungime != 18 || (control & RxLastBitsMask) != 0)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Citim raspunsul complet din FIFO;
    uint8_t raspuns[18] = {0};

    for (uint8_t i = 0; i < 18; i++)
    {
        if (!citireRegistru(FIFODataReg, raspuns[i]))
        {
            return 0;
        }
    }

    // Calculam CRC_A pentru cei 16 octeti primiti;
    uint8_t crcCalculat[2] = {0};

    if (!calculeazaCRC_A(raspuns, 16, crcCalculat))
        return 0;

    // Comparam CRC-ul calculat cu cel primit;
    if (crcCalculat[0] != raspuns[16] || crcCalculat[1] != raspuns[17])
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Copiem datele numai dupa validarea raspunsului;
    for (uint8_t i = 0; i < 16; i++)
    {
        date[i] = raspuns[i];
    }

    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
    - Transmite date prin MFRC522 si asteapta confirmarea ACK specifica MIFARE Classic.
    - Bufferul primit trebuie sa contina deja CRC_A.
*/
bool Cititor_RFID::transmite_cu_ack(const uint8_t *date, uint8_t lungime)
{

    // Pregatim registrele pentru transmisie;
    if (!scriereRegistru(CommandReg, PCD_Idle) ||       // Idle
        !scriereRegistru(ComIrqReg, ComIrq_ClearAll) || // Stergem IRQ
        !scriereRegistru(FIFOLevelReg, FlushBuffer)  || // Golim FIFO
        !scriereRegistru(BitFramingReg, TxFullByte))    // 8 biti/octet
    {
        return false;
    }

    // Introducem datele in FIFO;
    for (uint8_t i = 0; i < lungime; i++)
    {
        if (!scriereRegistru(FIFODataReg, date[i]))
        {
            return false;
        }
    }

    // Pornim transmisia radio;
    if (!scriereRegistru(CommandReg, PCD_Transceive) || 
        !scriereRegistru(BitFramingReg, StartSend))    
    {
        return false;
    }

    uint8_t irq = 0;
    uint32_t timpStart = HAL_GetTick();

    // Asteptam confirmarea cardului;
    while ((HAL_GetTick() - timpStart) < ACK_TimeoutMs)
    {
        if (!citireRegistru(ComIrqReg, irq))
        {
            scriereRegistru(CommandReg, PCD_Idle);
            return false;
        }

        // RxIRq, ErrIRq sau TimerIRq;
        if ((irq & ComIrq_TransceiveEvents) != 0)
        {
            break;
        }
    }

    // Citim informatiile despre raspuns;
    uint8_t erori = 0;
    uint8_t nrOcteti = 0;
    uint8_t control = 0;

    if (!citireRegistru(ErrorReg, erori)        ||
        !citireRegistru(FIFOLevelReg, nrOcteti) ||
        !citireRegistru(ControlReg, control))
    {
        return false;
    }

    // Incheiem comanda Transceive;
    if (!scriereRegistru(BitFramingReg, TxFullByte) ||
        !scriereRegistru(CommandReg, PCD_Idle))
    {
        return false;
    }

    // Verificam erorile, exceptand CRCErr;
    // Raspunsul ACK nu contine CRC;
    if ((erori & Error_WithoutCRC) != 0)
    {
        setEroare(EroareRFID::EroareScriere);
        return false;
    }

    // Verificam daca am primit un raspuns;
    if ((irq & RxIRq) == 0)
    {
        setEroare(EroareRFID::Timeout);
        return false;
    }

    // ACK ocupa un octet FIFO, dar are doar 4 biti valizi;
    if (nrOcteti != 1 || (control & RxLastBitsMask) != MIFARE_ACK_ValidBits)
    {
        setEroare(EroareRFID::EroareScriere);
        return false;
    }

    // Citim raspunsul din FIFO;
    uint8_t ack = 0;

    if (!citireRegistru(FIFODataReg, ack))
    {
        return false;
    }

    /* ACK:       xxxx 1010
       Masca:     0000 1111
                  ---------
       Rezultat:  0000 1010 = 0x0A
     - Conform datasheet-ului MIFARE Classic, secțiunea 9.3, valoarea 0x0A reprezintă confirmarea pozitivă ACK;
    */
    // Verificam cei 4 biti semnificativi ai raspunsului;
    if ((ack & MIFARE_ACK_Mask) != MIFARE_ACK)
    {
        setEroare(EroareRFID::EroareScriere);
        return false;
    }

    setEroare(EroareRFID::NicioEroare);
    return true;
}

/*
  - Spre deosebire de citire, scrierea se realizează în două etape, conform datasheet-ului NXP, secțiunea 12.3, pagina 22.
  - Scriem un bloc de date MIFARE Classic 1K folosind procedura WRITE in doua etape.
*/
uint8_t Cititor_RFID::scrieBloc(uint8_t bloc, const uint8_t date[16])
{

    /*
        - Verificam argumentele;
        - Protejam temporar MANUFACTURER BLOACK (0) si toate blcurile SECTOR TRAILER;
    */

    // verifcam ca data sa nu fie null , bloc nu mai mare de 63, nu egal cu 0 iar bloc % 4 == 3 sa nu scriem in SECTOR TRAILER
    if (date == nullptr || bloc > 63 || bloc == 0 || (bloc % 4) == 3)
    {
        setEroare(EroareRFID::EroareScriere);
        return 0;
    }
    // Verificam daca sesiunea Crypto1 este activa;
    uint8_t cryp1_s = 0; // se intelege mai bine

    if (!citireRegistru(Status2Reg, cryp1_s))
        return 0;
    if ((cryp1_s & MFCrypto1On) == 0)
    {
        setEroare(EroareRFID::AutentificareEsuata);
        return 0;
    }

    /*
        - ETAPA 1:
        Pregatim comanda WRITE si adresa blocului;
    */
    uint8_t comanda[4] = {PICC_MF_WRITE, bloc, 0, 0};

    if (!calculeazaCRC_A(comanda, 2, &comanda[2]))
        return 0;

    /*
        - Pregatim pentru ETAPA 2:
        -> 16 octeti de date + 2 octeti CRC_A
    */
    uint8_t buffer[18] = {0};

    for (uint8_t i = 0; i < 16; i++)
    {
        buffer[i] = date[i];
    }

    if (!calculeazaCRC_A(buffer, 16, &buffer[16]))
        return 0;

    // Transmitem comanda WRITE si verificam primul ACK;
    if (!transmite_cu_ack(comanda, 4))
        return 0;

    // Transmitem datele si verificam al doilea ACK;
    if (!transmite_cu_ack(buffer, 18))
        return 0;

    // Ambele etape au fost confirmate de card cu succes;
    setEroare(EroareRFID::NicioEroare);
    return 1;
}

/*
    - Modifica Key A din Sector Trailer.
    - Key B si drepturile de acces sunt pastrate.
*/
uint8_t Cititor_RFID::modificaKeyA(uint8_t sector, const uint8_t uid[4], const uint8_t cheieVeche[6], const uint8_t cheieNoua[6])
{

    // Verificam argumentele si sectorul solicitat;
    // Sectorul 0 este exclus intentionat;
    if (sector == 0 || sector >= 16 || uid == nullptr || cheieVeche == nullptr || cheieNoua == nullptr)
    {
        setEroare(EroareRFID::EroareScriere);
        return 0;
    }

    // Ultimul bloc al sectorului este Sector Trailer;
    uint8_t blocTrailer = (sector * 4) + 3;

    /*
     - Autentificam sectorul folosind vechea Key A;
     - Cardul trebuie sa fie deja selectat;
    */
    if (!autentificaBlocKeyA(blocTrailer, cheieVeche, uid))
        return 0;

    // Citim Sector Trailer existent;
    uint8_t trailer[16] = {0};

    if (!citesteBloc(blocTrailer, trailer))
        return 0;

    /*
     - Acceptam doar configuratia implicita unde Key B este citibila;
     - Astfel putem pastra toti octetii existenti fara sa distrugem Key B sau Access Bits;
    */
    if (!areAccesTransport(trailer))
    {
        setEroare(EroareRFID::OperatieNeimplementata);
        return 0;
    }

    /*
     - Inlocuim primii 6 octeti cu noua Key A;
     - Octetii 6-15 raman nemodificati;
     */
    for (uint8_t i = 0; i < 6; i++)
    {
        trailer[i] = cheieNoua[i];
    }

    /*
     - Pregatim prima etapa WRITE: 0xA0 + adresa blocului + CRC_A;
     */
    uint8_t comanda[4] = {PICC_MF_WRITE, blocTrailer, 0, 0};

    if (!calculeazaCRC_A(comanda, 2, &comanda[2]))
        return 0;

    /*
     - Pregatim a doua etapa WRITE: 16 octeti Sector Trailer + CRC_A;
     */
    uint8_t buffer[18] = {0};

    for (uint8_t i = 0; i < 16; i++)
    {
        buffer[i] = trailer[i];
    }

    if (!calculeazaCRC_A(buffer, 16, &buffer[16]))
        return 0;

    // Prima etapa: comanda WRITE si ACK;
    if (!transmite_cu_ack(comanda, 4))
        return 0;

    // A doua etapa: datele si ACK;
    if (!transmite_cu_ack(buffer, 18))
        return 0;

    // Cardul a confirmat ambele etape de scriere;
    setEroare(EroareRFID::NicioEroare);
    return 1;

}

uint8_t Cititor_RFID::selecteazaCard1K(uint8_t uid[RFID_UID_SIZE])
{
    // Buffer pentru raspunsul primit la comanda REQA;
    uint8_t atqa[2] = {0};

    // Primii 4 octeti reprezinta UID-ul, ultimul este BCC;
    uint8_t uidCL1[5] = {0};

    // Select Acknowledge, utilizat pentru identificarea tipului de card;
    uint8_t sak = 0;

    // Verificam validitatea bufferului primit;
    if (uid == nullptr)
    {
        setEroare(EroareRFID::EroareCitire);
        return 0;
    }

    // Detectam prezenta unui card in campul electromagnetic;
    if (!detecteazaCard(atqa))
    {
        return 0;
    }

    // Executam procedura ANTICOLLISION CL1;
    if (!citesteUID_CL1(uidCL1))
    {
        return 0;
    }

    // Nu acceptam carduri care necesita niveluri UID suplimentare;
    if (uidCL1[0] == PICC_CT)
    {
        setEroare(EroareRFID::CardNeautorizat);
        return 0;
    }

    // Executam procedura SELECT CL1;
    if (!selecteazaCard_CL1(uidCL1, sak))
    {
        return 0;
    }

    // Acceptam doar tipul de card utilizat in proiect;
    if (sak != SAK_MIFARE_Classic_1K)
    {
        setEroare(EroareRFID::CardNeautorizat);
        return 0;
    }

    // Copiem UID-ul in bufferul primit, fara octetul BCC;
    for (uint8_t i = 0; i < RFID_UID_SIZE; i++)
    {
        uid[i] = uidCL1[i];
    }

    // Cardul a fost selectat si este pregatit pentru autentificare;
    setEroare(EroareRFID::NicioEroare);

    return 1;
}

uint8_t Cititor_RFID::inchideSesiuneCuEroare(EroareRFID eroare)
{
    // Daca lipseste cardul, detecteazaCard() a readus cititorul in Idle.
    // Evitam cele doua asteptari de resetare numai daca putem confirma ca
    // ambele iesiri RF sunt active. Altfel incercam sa repornim antena.
    uint8_t txControl = 0;
    if (eroare != EroareRFID::CardAbsent ||
        !citireRegistru(TxControlReg, txControl) || (txControl & RFEnable) != RFEnable)
    {
        resetareSesiuneRFID();
    }

    // Restauram eroarea initiala dupa resetarea sesiunii;
    setEroare(eroare);

    // Semnalam esecul operatiei;
    return 0;
}
