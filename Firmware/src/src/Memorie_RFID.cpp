#include <Memorie_RFID.h>
#include "scheduler.h"

Memorie_RFID::Memorie_RFID() {}

// Seteaza eroarea;
void Memorie_RFID::setEroare(RFID_MEM_ERR eroare)
{
    ultimaEroare = eroare;
}

/*
 - Verifica daca fiecare locatie de 32 de biti din pagina Flash daca contine valoarea 0xFFFFFFFF;
 - Aceasta functie doar CITESTE memoria, nu face alte operatii;
*/
uint8_t Memorie_RFID::paginaEsteGoala() const
{
    // Parcurgem intreaga pagina din 4 in 4 octeti, adica din 32 in 32 de biti;
    for (uint32_t offset = 0; offset < this->DIMENSIUNE_PAGINA; offset += 4)
    {
        // Obtinem adresa locatiei curente;
        uint32_t adresa = this->ADRESA_FLASH + offset;

        /* 
            *** Citim continutul Flash direct din memorie a pagini 128[ULTIMA-PAGINA] ***

           - reinterpret_cast transforma adresa numerica intrun pointer fara nicio conversia a valori, * ia valoarea 
           efectiva si o atribuie lui valoare, iar volatile indica regulile de acces la memorie;

           - volatile ii spune compilatorului că accesul la acea locație de memorie trebuie 
           efectuat efectiv(real) și nu trebuie eliminat sau combinat arbitrar cu alte accesări volatile, mai 
           pe scurt ii spune compilatorului sa nu o optimizeze aceasta variabila etc.

           - const asigura ca doar citim prin acest pointer, si in niciun caz scriiere;
        */
        uint32_t valoare = *reinterpret_cast<volatile const uint32_t*>(adresa);
        //        val    = val_ef(adr_numerica(adresa) -> pointer de typ uint32_t);

        // O valoare diferita de 0xFFFFFFFF indica date.
        if (valoare != 0xFFFFFFFFU)
        {
            return 0;
        }

    }

    // Toata pagina este stearsa, se returneaza 1;
    return 1;
}

uint8_t Memorie_RFID::stergePaginaRez_RFID()
{
    // Resetam erorile ramase de la operatiile anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);
    memoryError.halFlash_ErrorHandle(HAL_OK);

    if (paginaEsteGoala()) //Evitam un ciclu inutil de stergere Flash;
    {
        return 1;
    }

    // Adresa paginii 128 (index 127);
    const uint32_t adresaPagina = ADRESA_FLASH;

    // Structura de configurare a operatiei de stergere;
    FLASH_EraseInitTypeDef configurareStergere = {0};

    // FLASH_TYPEERASE_PAGES permite stergerea individuala a uneia sau a mai multor pagini;
    configurareStergere.TypeErase = FLASH_TYPEERASE_PAGES;

    // STM32F103CBT6 dispune de un singur banc Flash;
    // Acest parametru este relevant in special pentru Mass Erase;
    configurareStergere.Banks = FLASH_BANK_1;

    // Specificam adresa de inceput a paginii care va fi stearsa;
    // 0x0801FC00 reprezinta pagina 128 (index 127);
    configurareStergere.PageAddress = adresaPagina;

    // Specificam numarul de pagini consecutive care vor fi sterse, incepand de la adresa definita prin PageAddress;
    // Valoarea 1 asigura stergerea unei singure pagini;
    configurareStergere.NbPages = 1;

    // Adresa paginii la care a aparut o eventuala eroare;
    uint32_t pageError = 0xFFFFFFFFU;

    // Deblocam controlerul Flash;
    HAL_StatusTypeDef status = HAL_FLASH_Unlock();

    if (status != HAL_OK)
    {
        memoryError.halFlash_ErrorHandle(status, false);

        setEroare(RFID_MEM_ERR::DeblocareEsuata);
        return 0;
    }

    // HAL sterge pagina intr-o singura operatie blocanta. Putem ceda executia
    // intre programari, dar nu putem imparti stergerea in bucati mai mici.
    status = HAL_FLASHEx_Erase(&configurareStergere, &pageError);

    // Verificam rezultatul operatiei de stergere;
    if (status != HAL_OK)
    {
        // Interpretam eroarea hardware prin clasa comuna;
        memoryError.halFlash_ErrorHandle(status);

        // Retinem eroarea specifica modulului RFID;
        setEroare(RFID_MEM_ERR::StergereEsuata);

        // Blocam controlerul chiar daca stergerea a esuat;
        HAL_FLASH_Lock();

        return 0;
    }

    // Blocam controlerul Flash;
    status = HAL_FLASH_Lock();

    if (status != HAL_OK)
    {
        memoryError.halFlash_ErrorHandle(status, false);

        setEroare(RFID_MEM_ERR::BlocareEsuata);
        return 0;
    }

    // verificam daca pagina a fost stearsa cu succes;
    if (!paginaEsteGoala())
    {
        setEroare(RFID_MEM_ERR::VerificareStergereEsuata);
        return 0;
    }

    // Toate operatiile au fost executate cu succes;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
    - Scrie un buffer de octeti in pagina Flash RFID;

    * Programarea se realizeaza in unitati de 16 biti;
    * Pagina trebuie sa fie complet stearsa;
    * Pentru lungimi impare completam ultimul octet cu 0xFF;
    * Verificam continutul memoriei dupa programare;
*/
uint8_t Memorie_RFID::scrieDate(const uint8_t* date, uint16_t lungime)
{
    // Resetam erorile ramase de la operatiile anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);
    memoryError.halFlash_ErrorHandle(HAL_OK);

    // Verificam daca pointerul este valid;
    if (date == nullptr)
    {
        setEroare(RFID_MEM_ERR::PointerInvalid);
        return 0;
    }

     // Verificam daca exista date pentru programare;
    if (lungime == 0)
    {
        setEroare(RFID_MEM_ERR::LungimeInvalida);
        return 0;
    }

    // Verificam daca datele incap in pagina rezervata;
    if (lungime > DIMENSIUNE_PAGINA)
    {
        setEroare(RFID_MEM_ERR::MemorieInsuficienta);
        return 0;
    }

    // Verificam daca pagina este goala, altfel nu putem scrie datele corect;
    if (!paginaEsteGoala())
    {
        // Comparam primii "lungime" octeti cu datele cerute si restul paginii
        // cu 0xFF (memorie stearsa). De exemplu, daca inlocuim 5 octeti cu 3,
        // ultimii 2 octeti vechi trebuie sa dispara chiar daca primii 3 coincid.
        const volatile uint8_t* pagina = reinterpret_cast<const volatile uint8_t*>(ADRESA_FLASH);
        uint32_t i = 0;
        while (i < DIMENSIUNE_PAGINA && pagina[i] == (i < lungime ? date[i] : 0xFFU))
            ++i;
        if (i == DIMENSIUNE_PAGINA)
            return 1;

        // efectuam stergerea paginii pentru a putea scrie datele;
        if (!stergePaginaRez_RFID())
        {
            return 0; 
        }
    }

    // Deblocam controlerul Flash;
    HAL_StatusTypeDef status = HAL_FLASH_Unlock();

    if (status != HAL_OK)
    {
        memoryError.halFlash_ErrorHandle(status, false);
        setEroare(RFID_MEM_ERR::DeblocareEsuata);
        return 0;
    }

     /*
        -  Parcurgem bufferul din 2 in 2 octeti, 
           deoarece memoria Flash se programeaza in unitati de 16 biti (half-word);
     */
    for (uint32_t i = 0; i < lungime; i += 2)
    {
        // Primul octet ocupa bitii 7:0;
        uint16_t halfWord = static_cast<uint16_t>(date[i]);

        // Verificam daca exista si al doilea octet;
        if ((i + 1) < lungime)
        {
            // Al doilea octet ocupa bitii 15:8;
            halfWord |= static_cast<uint16_t>(date[i + 1]) << 8;
        }
        else
        {
            /*
              - Lungimea bufferului este impara;
              - Completam bitii 15:8 cu 1,
                pastrand starea stearsa a ultimului octet;
            */
            halfWord |= 0xFF00U;
        }

        // Dupa stergere toti bitii sunt 1, deci 0xFFFF este deja in Flash.
        if (halfWord == 0xFFFFU)
            continue;

        // Controlerul ramane deblocat pe durata buclei. Task-urile independente
        // pot rula intre doua programari de 16 biti, fara sa modifice Flash-ul.
        scheduler_yield();
        uint32_t adresa = ADRESA_FLASH + i;

        // Programam cei 16 biti in memoria Flash;
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, adresa, halfWord);

        // Verificam rezultatul programarii;
        if (status != HAL_OK)
        {
            memoryError.halFlash_ErrorHandle(status);
            setEroare(RFID_MEM_ERR::ScriereEsuata);

            // Intrerupem programarea la prima eroare;
            break;
        }
    }

    
    // Blocam controlerul indiferent daca programarea a reusit sau a esuat;
    HAL_StatusTypeDef statusBlocare = HAL_FLASH_Lock();

    if (statusBlocare != HAL_OK)
    {
        memoryError.halFlash_ErrorHandle(statusBlocare, false);
        setEroare(RFID_MEM_ERR::BlocareEsuata);
        return 0;
    }

    // Verificam daca programarea a esuat;
    if (status != HAL_OK)
    {
        return 0;
    }

    //************************************************************************************//
    // - Verificam fiecare octet programat, comparand memoria Flash cu bufferul original; //
    //************************************************************************************//
    for (uint16_t i = 0; i < lungime; i++)
    {
        uint8_t valoare = *reinterpret_cast<volatile const uint8_t*>(ADRESA_FLASH + i);

        // Verificam daca octetul a fost scris corect;
        if (valoare != date[i])
        {
            setEroare(RFID_MEM_ERR::VerificareScriereEsuata);
            return 0;
        }
    }

    // Programarea si verificarea au reusit;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;

}

/*
   - Citeste un buffer de octeti din pagina Flash RFID;
 
   - Citirea nu necesita deblocarea controlerului Flash;
 
   Returneaza:
   * 1 - Citire efectuata cu succes;
   * 0 - Parametri invalizi;
 */
uint8_t Memorie_RFID::citesteDate(uint8_t *date, uint16_t lungime)
{

    // Resetam erorile operatiilor anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);
    memoryError.halFlash_ErrorHandle(HAL_OK);

    // Verificam pointerul catre bufferul destinatie;
    if (date == nullptr)
    {
        setEroare(RFID_MEM_ERR::PointerInvalid);
        return 0;
    }

    // Verificam lungimea solicitata;
    if (lungime == 0)
    {
        setEroare(RFID_MEM_ERR::LungimeInvalida);
        return 0;
    }

    // Nu permitem citirea in afara paginii rezervate;
    if (lungime > DIMENSIUNE_PAGINA)
    {
        setEroare(RFID_MEM_ERR::MemorieInsuficienta);
        return 0;
    }

    // Citim fiecare octet din memoria Flash;
    for (uint16_t i = 0; i < lungime; i++)
    {
        date[i] = *reinterpret_cast<volatile const uint8_t *>(ADRESA_FLASH + i);
    }

    // Citirea a fost efectuata;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
    - Calculeaza CRC32 folosind perifericul hardware al microcontrollerului STM32F103;
    - Sunt procesati toti octetii structurii DateCardRFID, exceptand membrul crc32;

    - Polinom hardware: 0x04C11DB7;
    - Valoare initiala: 0xFFFFFFFF;

    Returneaza:
        1 - Calcul efectuat cu succes;
        0 - Initializarea perifericului a esuat;
*/
uint8_t Memorie_RFID::calculeazaCRC32(const DateCardRFID &dateCard, uint32_t &rezultatCRC)
{
    // Resetam eroarea operatiilor anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);

    // Initializam rezultatul;
    rezultatCRC = 0;

    // Activam ceasul perifericului hardware CRC;
    __HAL_RCC_CRC_CLK_ENABLE();

    // Structura HAL pentru administrarea perifericului CRC;
    CRC_HandleTypeDef hcrc = {};

    // Selectam perifericul hardware CRC;
    hcrc.Instance = CRC;

    // Initializam perifericul folosind HAL;
    if (HAL_CRC_Init(&hcrc) != HAL_OK)
    {
        setEroare(RFID_MEM_ERR::InitializareCRCEsuata);
        return 0;
    }

    /*
        - Interpretam structura drept un sir de octeti;
        - Nu modificam continutul structurii;
        - Pointerul indica primul octet al structurii;
    */
    const uint8_t *date = reinterpret_cast<const uint8_t *>(&dateCard);

    // Buffer pentru cuvintele de 32 biti;
    uint32_t bufferCRC[CRC_WORD_COUNT] = {0};

    /*
        - Combinam cate 4 octeti intr-un uint32_t;
        - Primul octet este plasat in bitii 31:24;
        - Al doilea octet in bitii 23:16;
        - Al treilea octet in bitii 15:8;
        - Al patrulea octet in bitii 7:0;

        - Astfel pastram ordinea octetilor pentru calculul CRC;
    */
    for (uint32_t i = 0; i < CRC_WORD_COUNT; i++)
    {
        uint32_t offset = i * sizeof(uint32_t);

        bufferCRC[i] =
            (static_cast<uint32_t>(date[offset]) << 24)     |
            (static_cast<uint32_t>(date[offset + 1]) << 16) |
            (static_cast<uint32_t>(date[offset + 2]) << 8)  |
             static_cast<uint32_t>(date[offset + 3]);
    }

    /*
        - HAL_CRC_Calculate reseteaza valoarea CRC initialasi proceseaza bufferul de cuvinte de 32 biti;
        - Al treilea parametru reprezinta numarul de cuvinte de 32 biti;
    */
    rezultatCRC = HAL_CRC_Calculate(&hcrc, bufferCRC, CRC_WORD_COUNT);

    // Calculul CRC32 a fost finalizat;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
    - Verifica validitatea structurii DateCardRFID;
    - Verifica identificatorul, versiunea si CRC32;

    Returneaza:
        1 - Structura este valida;
        0 - Structura este invalida sau corupta;
*/
uint8_t Memorie_RFID::valideazaDateCard(const DateCardRFID &dateCard)
{
    // Resetam eroarea operatiilor anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);

    // Verificam identificatorul configuratiei RFID;
    if (dateCard.magic != RFID_MAGIC)
    {
        setEroare(RFID_MEM_ERR::SemnaturaInvalida);
        return 0;
    }

    // Verificam compatibilitatea versiunii structurii;
    if (dateCard.versiune != RFID_DATA_VERSION)
    {
        setEroare(RFID_MEM_ERR::VersiuneIncompatibila);
        return 0;
    }

    // Variabila pentru rezultatul recalcularii CRC32;
    uint32_t crcCalculat = 0;

    // Recalculam CRC32 pentru datele structurii;
    if (!calculeazaCRC32(dateCard, crcCalculat))
    {
        return 0;
    }

    // Comparam CRC32 calculat cu cel memorat in structura;
    if (crcCalculat != dateCard.crc32)
    {
        setEroare(RFID_MEM_ERR::CRCInvalid);
        return 0;
    }

    // Toate verificarile au fost efectuate cu succes;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
    - Pregateste structura DateCardRFID pentru salvare;
    - Completeaza identificatorul si versiunea;
    - Calculeaza CRC32;
    - Programeaza structura in memoria Flash;

    Returneaza:
        1 - Configuratie salvata cu succes;
        0 - Operatia a esuat;
*/
uint8_t Memorie_RFID::salveazaDateCard(const DateCardRFID &dateCard)
{
    // Resetam eroarea operatiilor anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);

    /*
        - Cream o copie locala a structurii primite;
        - Astfel nu modificam structura originala
          furnizata de apelant;
    */
    DateCardRFID dateSalvare = dateCard;

    // Configuram identificatorul structurii;
    dateSalvare.magic = RFID_MAGIC;

    // Configuram versiunea structurii;
    dateSalvare.versiune = RFID_DATA_VERSION;

    // Initializam octetul rezervat;
    dateSalvare.rezervat = 0;

    // Calculam CRC32 pentru structura pregatita;
    if (!calculeazaCRC32(dateSalvare, dateSalvare.crc32))
    {
        return 0;
    }

    /*
        - Interpretam structura ca un buffer de octeti;
        - Folosim metoda scrieDate deja implementata;
        - Dimensiunea structurii este de 36 octeti;
    */
    if (!scrieDate(reinterpret_cast<const uint8_t *>(&dateSalvare), sizeof(DateCardRFID)))
    {
        return 0;
    }

    // Configuratia RFID a fost salvata in Flash;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
    - Citeste configuratia RFID din memoria Flash;
    - Verifica integritatea structurii;
    - Returneaza datele numai daca sunt valide;

    Returneaza:
        1 - Configuratie incarcata cu succes;
        0 - Configuratie inexistenta sau invalida;
*/
uint8_t Memorie_RFID::incarcaDateCard(DateCardRFID &dateCard)
{
    // Resetam eroarea operatiilor anterioare;
    setEroare(RFID_MEM_ERR::NicioEroare);

    /*
        - Golim structura destinatie;
        - Evitam utilizarea unor date ramase de la o incarcare anterioara;
    */
    dateCard = {};

    // Verificam daca exista date in pagina RFID;
    if (paginaEsteGoala())
    {
        setEroare(RFID_MEM_ERR::DateInexistente);
        return 0;
    }

    // Structura temporara pentru citirea din Flash;
    DateCardRFID dateCitite = {};

    // Citim cei 36 octeti din memoria Flash;
    if (!citesteDate(reinterpret_cast<uint8_t *>(&dateCitite),sizeof(DateCardRFID)))
    {
        return 0;
    }

    // Verificam validitatea si integritatea datelor;
    if (!valideazaDateCard(dateCitite))
    {
        return 0;
    }

    /*
        - Copiem datele in structura destinatie numai dupa finalizarea tuturor verificarilor;
    */
    dateCard = dateCitite;

    // Configuratia RFID a fost incarcata cu succes;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}

/*
  Genereaza un buffer de octeti pseudoaleatorii;
 
  - Folosim seed-ul configurat la programarea MCU;
  - Combinam seed-ul cu timpul scurs de la pornire;
  - Initializam generatorul o singura data per obiect;
 
  Returneaza 1 la succes, 0 la eroare;
*/
uint8_t Memorie_RFID::genereazaDateAleatorii(uint8_t *date, uint16_t lungime)
{
    // Verificam pointerul catre buffer;
    if (date == nullptr)
    {
        setEroare(RFID_MEM_ERR::PointerInvalid);
        return 0;
    }

    // Verificam lungimea solicitata;
    if (lungime == 0)
    {
        setEroare(RFID_MEM_ERR::LungimeInvalida);
        return 0;
    }

    // Initializam generatorul la prima solicitare;
    if (!generatorInitializat)
    {
        // Combinam seed-ul individual cu timpul curent;
        uint32_t seed = RANDOM_SEED ^ HAL_GetTick();

        // Initializam generatorul pseudoaleatoriu;
        srand(seed);

        // Evitam reinitializarea la fiecare apel;
        generatorInitializat = true;
    }

    // Generam cate un octet pseudoaleatoriu;
    for (uint16_t i = 0; i < lungime; i++)
    {
        // Extragem ultimii 8 biti din rezultatul rand();
        date[i] = static_cast<uint8_t>(rand() & 0xFFU);
    }

    setEroare(RFID_MEM_ERR::NicioEroare);
    return 1;
}

/*
    Genereaza o cheie Key A de 6 octeti (48 biti);
*/
uint8_t Memorie_RFID::genereazaKeyA(uint8_t keyA[RFID_KEY_SIZE])
{
    return genereazaDateAleatorii(keyA, RFID_KEY_SIZE);
}

/*
    Genereaza un credential de 16 octeti (128 biti);
*/
uint8_t Memorie_RFID::genereazaCredential(uint8_t credential[RFID_CREDENTIAL_SIZE])
{
    return genereazaDateAleatorii(credential, RFID_CREDENTIAL_SIZE);
}

/*
    - Executa toate operatiile necesare generari date card; 
*/
uint8_t Memorie_RFID::genereazaDateCard(DateCardRFID &dateCard)
{
    // Generam cheia Key A de 6 octeti;
    if (!genereazaKeyA(dateCard.keyA))
    {
        return 0;
    }

    // Generam datele de verificare de 16 octeti;
    if (!genereazaCredential(dateCard.credential))
    {
        return 0;
    }

    // Generarea datelor a fost realizata cu succes;
    setEroare(RFID_MEM_ERR::NicioEroare);

    return 1;
}