#include "Aplicatie.h"
#include <cstdlib>
#include <cstring>

// Fara RTC, ceasul porneste la data compilarii si avanseaza cu SysTick.
// Cele trei functii pentru calculul orei sunt static deoarece le folosim
// doar in Aplicatie.cpp. Numele lor raman interne acestui fisier.
static time_t oraCompilarii()
{
    const char luni[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char luna[] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
    tm t = {};
    t.tm_year = atoi(__DATE__ + 7) - 1900;
    t.tm_mon = (strstr(luni, luna) - luni) / 3;
    t.tm_mday = atoi(__DATE__ + 4);
    t.tm_hour = atoi(__TIME__);
    t.tm_min = atoi(__TIME__ + 3);
    t.tm_sec = atoi(__TIME__ + 6);
    return mktime(&t);
}

// Convertim doua cifre consecutive intr-un numar.
static int douaCifre(const char *cifre, int pozitie)
{
    int zeci = cifre[pozitie] - '0';
    int unitati = cifre[pozitie + 1] - '0';
    return zeci * 10 + unitati;
}

// Formatul introdus pe tastatura este HHMMZZLLAAAA.
static bool seteazaCeas(time_t &ceas, const char *cifre)
{
    tm t = {};
    t.tm_hour = douaCifre(cifre, 0);
    t.tm_min = douaCifre(cifre, 2);
    t.tm_mday = douaCifre(cifre, 4);
    t.tm_mon = douaCifre(cifre, 6) - 1;
    t.tm_year = atoi(cifre + 8) - 1900;
    if (t.tm_year < 100 || t.tm_year > 199) return false;

    // mktime normalizeaza inclusiv 31 februarie. Acceptam doar data originala.
    time_t valoare = mktime(&t);
    char verificare[13];
    if (valoare == time_t(-1) || !strftime(verificare, sizeof(verificare), "%H%M%d%m%Y", &t)
        || strcmp(verificare, cifre) != 0) return false;
    ceas = valoare;
    return true;
}


Aplicatie::Aplicatie()
{
    ceas = oraCompilarii();
}

// La iesire din meniu stergem si codurile folosite pentru schimbarea parolei.
void Aplicatie::principal()
{
    ecran = config_system.este_blocat() ? Ecran::Blocat : Ecran::Principal;
    numarCifre = 0;
    steluta = false;
    memset(cod, 0, sizeof(cod));
    memset(vechi, 0, sizeof(vechi));
    memset(nou, 0, sizeof(nou));
    if (ecran == Ecran::Blocat)
        oled.afiseazaBlocare(config_system.get_secunde_blocare(), config_system.este_alarma());
    else
    {
        uint8_t procent = batt.procentBaterie();
        oled.afiseazaPrincipal(nullptr, ora, data, batt.getUltimaEroare() == BATT_ERR::NicioEroare, procent);
    }
}

void Aplicatie::actualizeazaOra()
{
    tm *t = localtime(&ceas);
    strftime(ora, sizeof(ora), "%H:%M", t);
    strftime(data, sizeof(data), "%d/%m/%Y", t);
}

void Aplicatie::deschide()
{
    if (config_system.este_alarma() || config_system.get_contor_parola() || config_system.este_blocat())
        config_system.parola_corecta();
    buzz.stop();
    oled.afiseazaSimbol(true);
    ecran = Ecran::Deschidere;
    inceput = HAL_GetTick();
    segment = 0;
}

void Aplicatie::mesaj()
{
    ecran = Ecran::Mesaj;
    inceput = HAL_GetTick();
}

void Aplicatie::actualizeazaTimp(uint32_t acum)
{
    // Scaderea pe uint32_t ramane corecta si cand HAL_GetTick revine
    // la zero dupa 49,7 zile. Pastram si milisecundele peste secunda.
    uint32_t milisecunde = acum - ultimaSecunda;
    if (milisecunde >= 1000)
    {
        ultimaSecunda += 1000;
        ++ceas;
        actualizeazaOra();
        if (config_system.este_blocat())
        {
            uint16_t ramase = config_system.get_secunde_blocare();
            config_system.actualizeaza_blocare(ramase ? ramase - 1 : 0);
            if (!config_system.este_blocat()) buzz.stop();
            if (ecran == Ecran::Blocat) principal();
        }
        else if (ecran == Ecran::Principal && ceas % 60 == 0 && !steluta)
            principal();
    }
}

bool Aplicatie::afisareTemporara(uint32_t acum)
{
    // Mesajele si miscarea servoului nu opresc scanarea tastaturii.
    uint32_t trecut = acum - inceput;
    if (ecran == Ecran::Inchidere)
    {
        // Stingem LED-ul dupa 0,5 s si pastram mesajul pe ecran pana la 3 s.
        if (rosuAprins && trecut >= LED_ROSU_MS)
        {
            leds.stingeRosu();
            rosuAprins = false;
        }
        if (trecut >= MESAJ_INCHIDERE_MS) principal();
        return true;
    }
    if (ecran == Ecran::Mesaj)
    {
        if (trecut >= 1500) principal();
        return true;
    }
    if (ecran == Ecran::Deschidere)
    {
        if (trecut >= 400 + segment * 50u)
        {
            if (segment == 0)
            {
                // Mentinem pozitia deschisa pana la comanda de inchidere.
                servo.open();
                buzz.beep(BEEP_SERVO_MS);
                leds.stingeRosu();
                leds.aprindeVerde();
            }
            if (segment <= 14) oled.afiseazaDeblocare(segment++);
            else
            {
                oled.afiseazaDeblocat();
                ecran = Ecran::Deschis;
            }
        }
        return true;
    }
    return false;
}

bool Aplicatie::verificaRFID(uint32_t acum)
{
    // Un card valid poate debloca seiful si in pauza de cinci minute.
    // Nu repetam deschiderea cat timp cardul ramane pe cititor.
    if ((ecran == Ecran::Principal || ecran == Ecran::Cod || ecran == Ecran::Blocat)
        && acum - ultimaCitire >= 150)
    {
        ultimaCitire = acum;
        bool valid = cititor_mfrc522.verificaCard();
        EroareRFID eroare = cititor_mfrc522.getUltimaEroare();
        if (eroare == EroareRFID::CardAbsent) cardPrezent = false;
        else if (!cardPrezent && eroare != EroareRFID::EroareFlash)
        {
            cardPrezent = true;
            if (valid) deschide();
            else
            {
                if (eroare == EroareRFID::CardNeautorizat) oled.afiseazaRezultatRFID(false);
                else oled.afiseazaEroareRFID();
                mesaj();
            }
            return true;
        }
    }
    return false;
}

void Aplicatie::setari(char tasta)
{
    bool cifra = tasta >= '0' && tasta <= '9';
    switch (ecran)
    {
    case Ecran::Setari:
        if (tasta == '1') { ecran = Ecran::CodCard; oled.afiseazaMeniuPasswordRFID(); }
        if (tasta == '2') { ecran = Ecran::Limba; oled.afiseazaMeniuLimba(); }
        if (tasta == '3') { ecran = Ecran::DataOra; oled.afiseazaMeniuDataOra(); }
        if (tasta == '4') principal();
        break;

    case Ecran::CodCard:
        if (tasta == '1') { ecran = Ecran::CodNou; oled.afiseazaPasswordNou(0, false, true); }
        if (tasta == '2')
        {
            ecran = Ecran::Card;
            oled.afiseazaMemorareRFID(false);
            oled.modificaRand(1, "# OK    * Cancel");
        }
        if (tasta == '3') { ecran = Ecran::Setari; oled.afiseazaSetari(); }
        break;

    case Ecran::CodNou:
    case Ecran::Confirmare:
        if (!cifra) break;
        cod[numarCifre++] = tasta;
        if (numarCifre < PAROLA_LUNGIME) oled.afiseazaPasswordNou(numarCifre, ecran == Ecran::Confirmare, true);
        else if (ecran == Ecran::CodNou)
        {
            strcpy(nou, cod);
            numarCifre = 0;
            ecran = Ecran::Confirmare;
            oled.afiseazaPasswordNou(0, true, true);
        }
        else
        {
            if (strcmp(nou, cod)) oled.afiseazaPasswordDiferit();
            else oled.afiseazaPasswordSalvat(config_system.schimba_parola(vechi, nou));
            mesaj();
        }
        break;

    case Ecran::Card:
        // Scriem cardul o singura data, numai dupa confirmare explicita.
        if (tasta == '#')
        {
            oled.afiseazaMemorareRFID(true);
            cardPrezent = true;
            oled.afiseazaRFIDSalvat(cititor_mfrc522.stocareCard()); // pentru test resetareCard(), for release stocareCard();
            mesaj();
        }
        break;

    case Ecran::Limba:
        if (tasta == '3') { ecran = Ecran::Setari; oled.afiseazaSetari(); }
        if (tasta == '1' || tasta == '2')
        {
            oled.setEnglish(tasta == '2');
            oled.afiseazaLimbaSchimbata();
            mesaj();
        }
        break;

    case Ecran::DataOra:
    {
        if (!cifra) break;
        cod[numarCifre++] = tasta;
        char model[] = "xx:xx - xx/xx/xxxx";
        const uint8_t pozitii[] = {0,1,3,4,8,9,11,12,14,15,16,17};
        for (uint8_t i = 0; i < numarCifre; ++i) model[pozitii[i]] = cod[i];
        oled.modificaRand(2, model);
        if (numarCifre == 12)
        {
            bool valid = seteazaCeas(ceas, cod);
            actualizeazaOra();
            oled.afiseazaDataOraSalvate(valid);
            mesaj();
        }
        break;
    }
    default: break;
    }
}

void Aplicatie::proceseazaTasta(char tasta, uint32_t acum)
{
    if (ecran == Ecran::Deschis)
    {
        // Masuram de cand seiful este deschis, inclusiv daca # era deja
        // apasat la finalul animatiei. La eliberare reluam masurarea de la zero.
        if (keypad.tastaApasata() != '#')
        {
            diezApasat = false;
            return;
        }
        if (!diezApasat)
        {
            apasare = acum;
            diezApasat = true;
        }
        if (acum - apasare >= APASARE_INCHIDERE_MS)
        {
            diezApasat = false;
            servo.close();
            buzz.beep(BEEP_SERVO_MS);
            leds.stingeVerde();
            leds.aprindeRosu();
            rosuAprins = true;
            inceput = HAL_GetTick();
            ecran = Ecran::Inchidere;
            oled.afiseazaIncuiere(ora, data);
        }
        return;
    }

    bool cifra = tasta >= '0' && tasta <= '9';

    // Din ecranul principal prima cifra conteaza deja la parola.
    if (ecran == Ecran::Principal)
    {
        if (tasta == '*') { steluta = true; apasare = acum; }
        if (keypad.tastaApasata() != '*') steluta = false;
        if (steluta && acum - apasare >= APASARE_SETARI_MS)
        {
            ecran = Ecran::CodSetari;
            ultimaTasta = acum;
            oled.afiseazaCodSetari(0, true);
        }
        else if (cifra)
        {
            ultimaTasta = acum;
            ecran = Ecran::Cod;
            oled.afiseazaPassword(0, MAX_INCERCARI - config_system.get_contor_parola(),
                                  true, config_system.este_alarma());
        }
        else return;
    }

    if (tasta == '*' || (ecran != Ecran::Principal && acum - ultimaTasta >= INACTIVITATE_MS))
    {
        principal();
        return;
    }
    if (!tasta) return;
    ultimaTasta = acum;
    buzz.beep(35);

    if (ecran != Ecran::Cod && ecran != Ecran::CodSetari)
    {
        setari(tasta);
        return;
    }

    // Aceleasi limite de incercari pentru deschidere si accesul la setari.
    if (!cifra) return;
    cod[numarCifre++] = tasta;
    if (numarCifre < PAROLA_LUNGIME)
    {
        oled.modificaPassword(numarCifre, true);
        return;
    }
    numarCifre = 0;
    if (!config_system.verifica_parola(cod))
    {
        config_system.parola_gresita();
        if (config_system.este_blocat())
        {
            buzz.startPattern(100, 900);
            principal();
        }
        else oled.afiseazaPasswordIncorect(MAX_INCERCARI - config_system.get_contor_parola(),
                                           config_system.este_alarma(), 0, true);
    }
    else if (ecran == Ecran::Cod) deschide();
    else
    {
        if (config_system.get_contor_parola() || config_system.este_alarma())
            config_system.parola_corecta();
        strcpy(vechi, cod);
        ecran = Ecran::Setari;
        oled.afiseazaSetari();
    }
}
