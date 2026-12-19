#include <Safe.h>
#include <string.h>

Safe::Safe() 
{
    strcpy(parola, PAROLA_DEFAULT);
    parola_schimbata = false;
    
    if(!sys_clk_config())
    {
        /// de adaugat error_handle;
    }
    flash_incarca();
}

bool Safe::sys_clk_config()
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

void Safe::flash_incarca() // citim datele din Flash
{
    DateSeif* date = (DateSeif*) FLASH_PAGINA;

    // daca primul caracter nu e 0xFF, inseamna ca in flash avem datele noastre
    if(date->parola[0] != 0xFF)
    {
        strcpy(parola, date->parola);
        parola_schimbata = date->schimbata;
    }
}


bool Safe::flash_salveaza() // scriem datele in Flash
{
    DateSeif date;

    strcpy(date.parola, parola);
    date.schimbata = parola_schimbata ? 1 : 0;

    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef erase = {};
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = FLASH_PAGINA;
    erase.NbPages = 1;

    uint32_t eroare = 0;

    if(HAL_FLASHEx_Erase(&erase, &eroare) != HAL_OK)
    {
        HAL_FLASH_Lock();
        return false;
    }

    uint16_t* p = (uint16_t*) &date;
    uint32_t adresa = FLASH_PAGINA;

    for(uint32_t i = 0; i < sizeof(DateSeif) / 2; i++)
    {
        if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, adresa, p[i]) != HAL_OK)
        {
            HAL_FLASH_Lock();
            return false;
        }
        adresa += 2;
    }

    HAL_FLASH_Lock();
    return true;
}


bool Safe::verifica_parola(const char* parola_introdusa)  // verifica parola
{
    if(strcmp(parola, parola_introdusa) == 0)
    {
        return true;
    }
    return false;
}


bool Safe::schimba_parola(const char* parola_veche, const char* parola_noua) // schimba parola
{
    if(!verifica_parola(parola_veche))
    {
        return false;
    }

    strncpy(parola, parola_noua, PAROLA_LUNGIME);
    parola[PAROLA_LUNGIME] = '\0';

    parola_schimbata = true;

    return flash_salveaza();
}


bool Safe::este_parola_default() // verifica dac parola este cea default
{
    return !parola_schimbata;
}