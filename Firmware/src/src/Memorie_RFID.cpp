#include <Memorie_RFID.h>

Memorie_RFID::Memorie_RFID()
{



}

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

    // Executam stergerea paginii;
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
    for (uint16_t i = 0; i < lungime; i += 2)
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

        // Calculam adresa Flash pentru halfword-ul curent;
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

    - Organizarea datelor pentru operatiile RFID;

    AVem la dispozitie 1024 octeti, din care vom folosi doar 36 octerit in urmatoarea structura:
        - magic: Identifica existenta unei configuratii RFID;
        - versiune: Versiune structura;
        - rezervat: RESERVED
        - uid: 
        - keyA 
        - credential 
        - crc32 

*/