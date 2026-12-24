#include <System.h>
#include <string.h>

System::System() 
{
    strcpy(parola, PAROLA_DEFAULT);
    parola_schimbata = false;
    contor_parola_incorecta = 0;
    alarma = false;
    blocat = false;
    secunde_blocare = 0;
    ultimaEroare = EroareSeif::NicioEroare;
    
    if(!sys_clk_config())
    {
        setEroare(EroareSeif::EroareCeas);
    }
    flash_incarca();
}

bool System::sys_clk_config()
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

    // Configuram oscilatorul extern HSE de 8 MHz;
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;

    // Configuram PLL pentru obtinerea frecventei de 72 MHz;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    // PLLCLK = 8 MHz * 9 = 72 MHz;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        return false;
    }

    // Selectam ceasurile pe care le configuram;
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2;

    // Selectam PLL ca sursa principala de ceas;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;

    // AHB = 72 MHz;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

    // APB1 = 36 MHz;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;

    // APB2 = 72 MHz;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    // Aplicam configuratia ceasurilor;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        return false;
    }

    return true;
}

uint16_t System::calculeaza_suma(const uint8_t* date, uint16_t lungime)
{
    uint16_t suma = 0;

    for(uint16_t i = 0; i < lungime; i++)
    {
        suma = suma + date[i];
    }

    return suma;
}

void System::flash_incarca() // citim datele din Flash
{
        // Citim structura in RAM pentru a putea recalcula suma de control
        // fara sa scriem la adresa paginii Flash.
        DateSeif date = *reinterpret_cast<const DateSeif*>(FLASH_PAGINA);

        if(date.magic != MAGIC_SEIF)
        {
            return;
        }
        // La salvare, campul suma_control era zero in momentul calculului.
        // Refacem aceeasi stare pe copie si pastram separat suma de comparat.
        uint16_t suma_salvata = date.suma_control;
        date.suma_control = 0;
        uint16_t suma_calculata = calculeaza_suma((uint8_t*) &date, sizeof(DateSeif));

        if(suma_salvata != suma_calculata)
        {
            setEroare(EroareSeif::DateFlashInvalide);
            return;
        }

        strcpy(parola, date.parola);
        parola_schimbata = (date.parola_schimbata != 0);
        contor_parola_incorecta = date.contor_parola_incorecta;
        alarma = (date.alarma != 0);
        blocat = (date.blocat != 0);
        secunde_blocare = date.secunde_blocare;
}


bool System::flash_salveaza() // scriem datele in Flash
{
    DateSeif date = {};

    date.magic = MAGIC_SEIF;
    strcpy(date.parola, parola);
    date.parola_schimbata = parola_schimbata ? 1 : 0;
    date.contor_parola_incorecta = contor_parola_incorecta;
    date.alarma = alarma ? 1 : 0;
    date.blocat = blocat ? 1 : 0;
    date.padding = 0;
    date.secunde_blocare = secunde_blocare;
    date.suma_control = 0;
    date.suma_control = calculeaza_suma((uint8_t*) &date, sizeof(DateSeif));

    // Comparam cu datele persistente. De exemplu, doua apeluri porneste_alarma()
    // consecutive necesita o singura scriere daca prima a reusit. Daca a esuat,
    // diferenta fata de Flash permite o noua incercare.
    if(memcmp(reinterpret_cast<const void*>(FLASH_PAGINA), &date, sizeof(date)) == 0)
    {
        setEroare(EroareSeif::NicioEroare);
        return true;
    }

    if(HAL_FLASH_Unlock() != HAL_OK)
    {
        setEroare(EroareSeif::EroareFlash);
        return false;
    }

    FLASH_EraseInitTypeDef erase = {};
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = FLASH_PAGINA;
    erase.NbPages = 1;

    uint32_t eroare = 0;

    // Stergerea ramane blocanta. Daca esueaza, blocam din nou controlerul
    // inainte de a raporta eroarea si oprim salvarea.
    if(HAL_FLASHEx_Erase(&erase, &eroare) != HAL_OK)
    {
        HAL_FLASH_Lock();
        setEroare(EroareSeif::EroareFlash);
        return false;
    }

    // STM32F1 programeaza cate 16 biti. Avansam adresa cu doi octeti
    // dupa fiecare scriere reusita, pana acoperim structura DateSeif.
    uint16_t* p = (uint16_t*) &date;
    uint32_t adresa = FLASH_PAGINA;
    uint16_t nr_halfword = sizeof(DateSeif) / 2;

    for(uint16_t i = 0; i < nr_halfword; i++)
    {
        if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, adresa, p[i]) != HAL_OK)
        {
            HAL_FLASH_Lock();
            setEroare(EroareSeif::EroareFlash);
            return false;
        }
        adresa += 2;
    }

    HAL_FLASH_Lock();
    setEroare(EroareSeif::NicioEroare);
    return true;
}

bool System::parola_valida(const char* parola_de_verificat)
{
    if(parola_de_verificat == nullptr)
    {
        return false;
    }

    if(strlen(parola_de_verificat) != PAROLA_LUNGIME)
    {
        return false;
    }

    for(uint8_t i = 0; i < PAROLA_LUNGIME; i++)
    {
        if(parola_de_verificat[i] < '0' || parola_de_verificat[i] > '9')
        {
            return false;
        }
    }

    return true;
}

bool System::verifica_parola(const char* parola_introdusa)  // verifica parola
{
    if(parola_valida(parola_introdusa) == false)
    {
        setEroare(EroareSeif::ParolaInvalida);
        return false;
    }

    if(strcmp(parola, parola_introdusa) == 0)
    {
        return true;
    }
    return false;
}


bool System::schimba_parola(const char* parola_veche, const char* parola_noua) // schimba parola
{
    if(verifica_parola(parola_veche) == false)
    {
        setEroare(EroareSeif::ParolaVecheGresita);
        return false;
    }

    if(parola_valida(parola_noua) == false)
    {
        setEroare(EroareSeif::ParolaInvalida);
        return false;
    }

    strncpy(parola, parola_noua, PAROLA_LUNGIME);
    parola[PAROLA_LUNGIME] = '\0';

    parola_schimbata = true;

    return flash_salveaza();
}

bool System::este_parola_default() // verifica daca parola este cea default
{
    return !parola_schimbata;
}

uint8_t System::get_contor_parola()
{
    return contor_parola_incorecta;
}

void System::parola_gresita()
{
    if(contor_parola_incorecta < MAX_INCERCARI)
    {
        contor_parola_incorecta++;
    }

    if(contor_parola_incorecta >= MAX_INCERCARI)
    {
        alarma = true;
        blocat = true;
        secunde_blocare = TIMP_BLOCARE_SECUNDE;
    }

    flash_salveaza();
}

void System::parola_corecta()
{
    if(alarma == true || blocat == true)
    {
        alarma = false;
        blocat = false;
        secunde_blocare = 0;
    }

    contor_parola_incorecta = 0;
    flash_salveaza();
}

bool System::este_alarma()
{
    return alarma;
}


void System::porneste_alarma()
{
    alarma = true;
    flash_salveaza();
}


void System::opreste_alarma()
{
    alarma = false;
    flash_salveaza();
}


bool System::este_blocat()
{
    return blocat;
}


uint16_t System::get_secunde_blocare()
{
    return secunde_blocare;
}


void System::actualizeaza_blocare(uint16_t secunde)
{
    if(secunde > TIMP_BLOCARE_SECUNDE)
    {
        secunde = TIMP_BLOCARE_SECUNDE;
    }

    secunde_blocare = secunde;

    if(secunde == 0 && blocat == true)
    {
        blocat = false;
        // Dupa pauza permitem o noua serie de incercari, pastrand avertizarea.
        contor_parola_incorecta = 0;
        flash_salveaza();
    }
}


EroareSeif System::getLastError()
{
    return ultimaEroare;
}


void System::setEroare(EroareSeif eroare)
{
    ultimaEroare = eroare;
}

