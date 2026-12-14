
// Mario, include path la Display.h , il tot stergi, cum vede clasa unde implementezi metodele?
#include "Display_SSD1306.h"
#include <string.h>
#include <stdio.h> // Include snprintf pentru formatarea textelor cu limita de dimensiune.

// TABELELE FONTULUI: date pentru desenare, nu logica de seif.
// Font monocrom 5x7: un grup are cinci coloane, iar bitii 0..6 ai fiecarei coloane indica pixelii de sus in jos.
const uint8_t Display::litere[26][5] = // Defineste tabelul constant al literelor, comun tuturor instantelor clasei.
{ // Deschide initializarea fontului A..Z.
    {126, 9, 9, 9, 126}, // Defineste cele cinci coloane ale literei A.
    {127, 73, 73, 73, 54}, // Defineste litera B; numerele sunt masti de pixeli, nu adrese de registre.
    {62, 65, 65, 65, 34}, // Defineste litera C.
    {127, 65, 65, 34, 28}, // Defineste litera D.
    {127, 73, 73, 73, 65}, // Defineste litera E.
    {127, 9, 9, 9, 1}, // Defineste litera F.
    {62, 65, 73, 73, 122}, // Defineste litera G.
    {127, 8, 8, 8, 127}, // Defineste litera H.
    {0, 65, 127, 65, 0}, // Defineste litera I.
    {32, 64, 65, 63, 1}, // Defineste litera J.
    {127, 8, 20, 34, 65}, // Defineste litera K.
    {127, 64, 64, 64, 64}, // Defineste litera L.
    {127, 2, 12, 2, 127}, // Defineste litera M.
    {127, 4, 8, 16, 127}, // Defineste litera N.
    {62, 65, 65, 65, 62}, // Defineste litera O.
    {127, 9, 9, 9, 6}, // Defineste litera P.
    {62, 65, 81, 33, 94}, // Defineste litera Q.
    {127, 9, 25, 41, 70}, // Defineste litera R.
    {38, 73, 73, 73, 50}, // Defineste litera S.
    {1, 1, 127, 1, 1}, // Defineste litera T.
    {63, 64, 64, 64, 63}, // Defineste litera U.
    {31, 32, 64, 32, 31}, // Defineste litera V.
    {63, 64, 56, 64, 63}, // Defineste litera W.
    {99, 20, 8, 20, 99}, // Defineste litera X.
    {7, 8, 112, 8, 7}, // Defineste litera Y.
    {97, 81, 73, 69, 67} // Defineste litera Z, ultima intrare a tabelului.
}; // Incheie cele 26 de litere constante.

const uint8_t Display::cifre[10][5] = // Defineste cele zece cifre in aceeasi organizare de cinci coloane.
{ // Deschide initializarea cifrelor.
    {62, 81, 73, 69, 62}, // Defineste cifra 0.
    {0, 66, 127, 64, 0}, // Defineste cifra 1.
    {98, 81, 73, 73, 70}, // Defineste cifra 2.
    {34, 65, 73, 73, 54}, // Defineste cifra 3.
    {24, 20, 18, 127, 16}, // Defineste cifra 4.
    {39, 69, 69, 69, 57}, // Defineste cifra 5.
    {62, 73, 73, 73, 50}, // Defineste cifra 6.
    {1, 113, 9, 5, 3}, // Defineste cifra 7.
    {54, 73, 73, 73, 54}, // Defineste cifra 8.
    {38, 73, 73, 73, 62} // Defineste cifra 9.
}; // Incheie tabelul constant al cifrelor.

const uint8_t Display::mastiPixeli[8] = {1, 2, 4, 8, 16, 32, 64, 128}; // Valorile celor opt biti, de jos in sus.

/*




!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!





            MARIO!, INTERFATA TREBUIE SA ARATE CA SI IN DIAGRAMA CU INTERFETE, AIA FACUTA DE TINE, NU DUPA URECHE!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!





!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!





*/

// METODA 01: Display - Creeaza obiectul si pregateste in RAM o imagine goala, cu octetul de control I2C. Nu configureaza pinii si nu trimite nimic pe OLED; hardware-ul este pregatit ulterior prin begin.
Display::Display()
{
   stergeBuffer(); // Pregateste in RAM o imagine goala; OLED-ul nu este inca initializat.
}

/// METODA 02: begin - Configureaza PB6/PB7 si I2C1, asteapta stabilizarea, cauta adresa OLED, trimite configurarea 128x32, afiseaza un cadru gol si porneste panoul. Returneaza true la succes sau false la primul esec, cu eroarea memorata.
bool Display::begin() // Leaga operatiile de pornire, fiecare avand propria functie mica.
{ 
    initializat = false; // Nu presupunem ca o initializare precedenta este inca valabila.
    initializarePini(); // Configureaza PB6 si PB7.

    if (initializareI2C() == false) // Verifica configurarea perifericului STM32.
    { //  cazul initializarii I2C esuate.
        return false; // Pastreaza eroarea stabilita de initializareI2C.
    } 
        
    HAL_Delay(STABILIZARE_OLED_MS); // Asteapta stabilizarea OLED doar la pornire, nu la fiecare ecran.
    if (cautaOLED() == false) // Verifica raspunsul la adresele posibile.
    { // cazul OLED-ului absent.
        return false; // Opreste pornirea si pastreaza diagnosticul.
    } 
    
    if (configureazaOLED() == false) // Trimite parametrii de configurare 128x32.
    { // cazul configurarii SSD1306 esuate.
        return false; // Nu afiseaza o imagine pe un modul neconfigurat.
    } 

    initializat = true; // Permite transmiterea imaginii si controlul panoului.
    stergeBuffer(); // Pregateste o imagine goala in RAM.
    
    if (afiseaza() == false) // Trimite imaginea goala o singura data, la pornire.
    { // cazul primului cadru netransmis.
        return false; // Nu declara initializare completa daca prima imagine a esuat.
    } 
    return setPornit(true); // Porneste panoul numai dupa configurare si transmiterea cadrului initial.
} 


// METODA 03: getLastError - Returneaza prin valoare codul memorat in ultimaEroare, din lista EroareDisplay. Nu trimite pe I2C, nu modifica obiectul si nu returneaza un pointer la text.
EroareDisplay Display::getLastError() const // Defineste metoda declarata in header pentru consultarea erorii.
{ // citirea erorii.
    return ultimaEroare; // Returneaza o copie din lista EroareDisplay, nu un pointer la text.
} 

// METODA 04: esteInitializat - Returneaza valoarea lui initializat: true daca afisajul este pregatit pentru comunicatie, false inainte de pornire sau dupa un defect de transfer. Nu verifica din nou cablurile si nu spune daca panoul este aprins.
bool Display::esteInitializat() const // Defineste consultarea starii comunicatiei.
{ // consultarea.
    return initializat; // True inseamna ca begin a reusit si nu a aparut ulterior o eroare de transfer.
} 

// METODA 05: setEnglish - Retine true pentru texte in engleza sau false pentru romana. Alegerea se aplica mesajelor cerute ulterior; metoda nu redeseneaza imediat ecranul si nu salveaza limba in Flash.
void Display::setEnglish(bool engleza) // Schimba numai alegerea textelor afisajului.
{ // alegerea limbii.
    limbaEngleza = engleza; // Retine preferinta; ecranul se redeseneaza cand apelantul cere un mesaj nou.
}

// METODA 06: stergeBuffer - Pune zero in cei 512 octeti ai imaginii din RAM si pastreaza prefixul I2C pentru pixeli. Nu trimite nimic: textul deja vizibil pe OLED ramane pana cand se apeleaza afiseaza.
void Display::stergeBuffer() // Inlocuieste clear cu un nume care spune clar ce se sterge.
{ // golirea imaginii locale.
    buffer[0] = CONTROL_PIXELI; // Primul octet ramane prefixul I2C pentru date grafice.
    for (uint16_t index = 1; index <= OCTETI_IMAGINE; index++) // Parcurge simplu cei 512 octeti de imagine, de la 1 la 512.
    { // stergerea unui octet din RAM.
        buffer[index] = 0; // Stinge in RAM cei opt pixeli ai octetului, fara comanda I2C.
    } 
}

// METODA 07: stergeRand - Goleste in RAM numai cei 128 de octeti ai randului primit, numerotat 0..3, pastrand ceilalti trei randuri. Nu transmite pe OLED; pentru un rand invalid memoreaza ParametruInvalid si iese.
void Display::stergeRand(uint8_t rand) // Sterge numai unul dintre cele patru randuri de opt pixeli.
{ //  verificarea randului primit.
    if (rand > ULTIMA_PAGINA) // Randurile permise sunt 0, 1, 2 si 3.
    { // Deschide cazul unui rand inexistent.
        setEroare(EroareDisplay::ParametruInvalid); // Retine eroarea, fara scriere in afara bufferului.
        return; // Paraseste metoda fara a modifica imaginea.
    } 

    uint16_t inceput = uint16_t(1 + rand * LATIME); // Sare peste prefix si peste paginile anterioare randului.
    for (uint16_t coloana = 0; coloana < LATIME; coloana++) // Parcurge numai cei 128 octeti ai randului ales.
    { // stergerea unei coloane de opt pixeli.
        buffer[inceput + coloana] = 0; // Goleste coloana randului, pastrand ceilalti trei randuri.
    } 
} 

// METODA 08: deseneazaPixel - Primeste coordonatele x/y si starea aprins, gaseste octetul si bitul pixelului, apoi aprinde sau stinge numai acel bit in RAM. Ignora coordonatele din afara panoului si nu transmite pe I2C.
void Display::deseneazaPixel(int x, int y, bool aprins) // Modifica un singur bit de imagine.
{ // verificarea coordonatelor.
    if (x < 0 || x >= LATIME || y < 0 || y >= INALTIME) // Verifica limitele inainte de accesul la tablou.
    { // cazul pixelului in afara panoului.
        return; // Ignora pixelul, permitand taierea sigura la margine.
    } 
    
    uint16_t index = uint16_t(1 + x + (y / 8) * LATIME); // Include octetul de control si gaseste pagina verticala a pixelului.
    uint8_t masca = mastiPixeli[y % 8]; // Alege unul dintre cei opt biti, folosind un tabel mic de valori explicite.
    
    if (aprins == true) // Alege aprinderea sau stingerea ceruta.
    { // ramura de aprindere.
        buffer[index] = uint8_t(buffer[index] | masca); // Aprinde numai bitul selectat; ceilalti pixeli raman la fel.
    } 
    else // Alege stingerea acelui pixel.
    { // ramura de stingere.
        buffer[index] = uint8_t(buffer[index] & uint8_t(~masca)); // Stinge numai bitul selectat, pastrand ceilalti pixeli.
    } 
} 

// METODA 09: scrieCaracter - Primeste un caracter si pozitia lui, transforma literele mici in mari si deseneaza cinci coloane de font plus una libera. Inlocuieste si pixelii stinsi ai celulei de 6x8, fara actualizare fizica.
void Display::scrieCaracter(int x, int y, char caracter) // Deseneaza o singura litera/cifra, in locul unei functii mari pentru tot textul.
{ // pregatirea caracterului.
    if (caracter >= 'a' && caracter <= 'z') // Recunoaste literele mici ASCII.
    { // conversia pentru refolosirea fontului.
        caracter = char(caracter - 'a' + 'A'); // Transforma litera mica in mare; nu pastram un al doilea font.
    } 

    for (uint8_t coloana = 0; coloana < 6; coloana++) // Parcurge cinci coloane de litera si o coloana libera.
    { // desenarea unei coloane.
        uint8_t valoare = 0; // Coloana libera si caracterele necunoscute pornesc goale.
       
        if (coloana < 5) // Numai primele cinci coloane apartin desenului caracterului.
        { // citirea fontului.
            valoare = coloanaCaracter(caracter, coloana); // Citeste o singura coloana din tabel.
        } 
        deseneazaColoana(x + coloana, y, valoare); // Deseneaza coloana prin metoda mica deja explicata.
    } 
} 

// METODA 10: scrieText - Parcurge sirul primit si apeleaza scrieCaracter pentru fiecare caracter, avansand cu sase pixeli. Se opreste la terminator sau marginea dreapta, ignora pointerul nul/originea invalida si modifica doar RAM-ul.
void Display::scrieText(int x, int y, const char* text) // Scrie un sir, apeland repetat functia pentru un singur caracter.
{ // verificarea sirului.
    if (text == nullptr || x < 0 || y < 0 || y >= INALTIME) // Nu citeste un pointer nul si nu foloseste o origine invalida.
    { // cazul argumentelor neutilizabile.
        return; // Iese fara citire invalida sau modificarea ecranului fizic.
    }

    uint16_t index = 0; // Incepe cu primul caracter al textului.
   
    while (text[index] != '\0' && x <= LATIME - 6) // Continua pana la sfarsitul textului sau marginea dreapta.
    { // scrierea caracterului curent.
        scrieCaracter(x, y, text[index]); // Deseneaza un singur caracter in RAM.
        x = x + 6; // Avanseaza pozitia cu latimea celulei caracterului.
        index++; // Trece la urmatorul caracter din sir.
    } 
} 

// METODA 11: scrieRand - Primeste un rand 0..3 si un text, sterge numai acel rand din RAM si scrie noul text la inaltimea corespunzatoare. Nu afiseaza inca; pentru un rand invalid retine eroarea si iese.
void Display::scrieRand(uint8_t rand, const char* text) // Inlocuieste continutul unui singur rand din RAM.
{ // verificarea randului.
    if (rand > ULTIMA_PAGINA) // Nu permite alte randuri decat 0..3.
    { // cazul randului invalid.
        setEroare(EroareDisplay::ParametruInvalid); // Memoreaza argumentul gresit.
        return; // Nu modifica memoria imaginii.
    } 
    
    stergeRand(rand); // Goleste doar cei 128 B ai randului care va fi inlocuit.
    scrieText(0, rand * 8, text); // Transforma numarul randului in coordonata verticala.
} 

// METODA 12: afiseaza - Verifica initializarea, selecteaza toate coloanele/paginile si trimite bufferul de 513 B: un octet de control plus 512 B de imagine. Returneaza succesul I2C si nu sterge imaginea dupa transmitere.
bool Display::afiseaza() // Trimite simplu tot cadrul, fara dirtyPages sau comparatii de cache.
{ // actualizarea OLED.
    if (verificaInitializare() == false) // Verifica o singura data ca putem comunica.
    { // cazul display-ului neinitializat sau cu eroare de transport.
        return false; // Nu sterge imaginea; doar refuza un transfer nesigur.
    } 

    uint8_t zona[] = { // Pregateste fereastra pentru intregul panou.
        CONTROL_COMENZI, // Pachetul contine comenzi.
        COMANDA_COLOANE, PRIMA_COLOANA, ULTIMA_COLOANA, // Foloseste coloanele 0..127.
        COMANDA_PAGINI, PRIMA_PAGINA, ULTIMA_PAGINA // Foloseste paginile 0..3, adica toate cele 32 de linii.
    };

    if (transmite(zona, uint16_t(sizeof zona)) == false) // Configureaza zona inaintea datelor.
    { // Deschide cazul in care zona nu a putut fi selectata.
        return false; // Nu trimite imaginea intr-o pozitie necunoscuta.
    } 
    
    return transmite(buffer, OCTETI_TRANSMISIE); // Trimite prefixul si cei 512 B; NU sterge bufferul dupa transmitere.
} 

// METODA 13: modificaRand - Verifica randul 0..3, ii inlocuieste textul in RAM si trimite cadrul complet prin afiseaza. Continutul celorlalte trei randuri ramane la fel; returneaza false pentru rand invalid sau transfer esuat.
bool Display::modificaRand(uint8_t rand, const char* text) // O metoda publica pentru schimbarea unei singure informatii vizibile.
{ 
    if (rand > ULTIMA_PAGINA) // Verifica limita inainte de modificarea imaginii.
    { 
        setEroare(EroareDisplay::ParametruInvalid); // Explica de ce apelul nu poate fi executat.
        return false; // Nu trimite o imagine modificata gresit.
    } 
    scrieRand(rand, text); // Inlocuieste doar randul cerut din RAM; ceilalti trei raman.
    return afiseaza(); // Trimite imaginea completa simplu, pastrand continutul celorlalte randuri.
} 

// METODA: setLuminozitate - Primeste direct contrastul 0..255 si trimite numai comanda SSD1306 de contrast, dupa verificarea initializarii. Nu sterge si nu redeseneaza textul; returneaza succesul comunicatiei.
bool Display::setLuminozitate(uint8_t contrast) // Primeste direct o valoare de contrast 0..255, nu un indice de tablou.
{ // schimbarea contrastului.
    if (verificaInitializare() == false) // Nu trimite pe un periferic neinitializat; nu goleste ecranul.
    { // Deschide cazul in care nu putem comunica.
        return false; // Pastreaza imaginea si diagnosticul existent.
    } 
    uint8_t comenzi[] = {CONTROL_COMENZI, COMANDA_CONTRAST, contrast}; // Pregateste doar comanda de contrast si valoarea ceruta.
    return transmite(comenzi, uint16_t(sizeof comenzi)); // Trimite schimbarea fara clear, redesenare sau modificarea Password-ului.
} 

// METODA: luminozitateMinima - Apeleaza setLuminozitate cu valoarea numita CONTRAST_MINIM, adica 1, si returneaza rezultatul. Nu decide cand intra seiful in standby.
bool Display::luminozitateMinima() // O metoda mica pentru o singura treapta de contrast.
{ // cererea treptei minime.
    return setLuminozitate(CONTRAST_MINIM); // Foloseste valoarea numita in header.
} 

// METODA: luminozitateMedie - Apeleaza setLuminozitate cu valoarea CONTRAST_MEDIU, adica 128, si returneaza rezultatul. Nu citeste taste si nu modifica imaginea.
bool Display::luminozitateMedie() // O metoda mica pentru treapta medie.
{ // cererea treptei medii.
    return setLuminozitate(CONTRAST_MEDIU); // Nu numara apasari pe # si nu decide standby-ul.
} 

// METODA: luminozitateMaxima - Apeleaza setLuminozitate cu valoarea CONTRAST_MAXIM, adica 255, si returneaza rezultatul. Nu numara apasarile pe #.
bool Display::luminozitateMaxima() // O metoda mica pentru treapta maxima.
{ // cererea treptei maxime.
    return setLuminozitate(CONTRAST_MAXIM); // Trimite valoarea maxima fara schimbarea pixelilor.
} 




// METODA: setPornit - Trimite comanda ON daca pornit=true sau OFF daca este false, dupa verificarea initializarii. Nu intrerupe alimentarea fizica si nu sterge bufferul imaginii; returneaza succesul transferului.
bool Display::setPornit(bool pornit) // Controleaza doar afisarea panoului, nu alimentarea fizica a modulului.
{ // alegerea comenzii ON/OFF.
    if (verificaInitializare() == false) // Cere comunicatie pregatita.
    { // cazul unei comunicatii indisponibile.
        return false; // Nu trimite si nu sterge bufferul.
    } 
    
    uint8_t comenzi[] = {CONTROL_COMENZI, COMANDA_OPRIRE}; // Pregateste implicit comanda de stingere a panoului.
    if (pornit == true) // Verifica daca apelantul a cerut aprinderea.
    { // cazul pornirii.
        comenzi[1] = COMANDA_PORNIRE; // Inlocuieste comanda OFF cu ON.
    }
    
    return transmite(comenzi, uint16_t(sizeof comenzi)); // Trimite numai comanda, fara sa schimbe imaginea din RAM.
} 

// METODA: afiseazaMesaj - Primeste patru texte, sterge bufferul din RAM, le deseneaza pe cele patru randuri si abia apoi trimite imaginea. Nu trimite un ecran gol intre mesaje si returneaza rezultatul afisarii.
bool Display::afiseazaMesaj(const char* rand1, const char* rand2, const char* rand3, const char* rand4) // Pregateste patru randuri, apoi face o singura actualizare.
{ //  construirea unui ecran nou.
    stergeBuffer(); // Curata doar imaginea din RAM; vechiul ecran fizic este inca vizibil in acest moment.
    scrieText(0, 0, rand1); // Deseneaza primul rand.
    scrieText(0, 8, rand2); // Deseneaza al doilea rand.
    scrieText(0, 16, rand3); // Deseneaza al treilea rand.
    scrieText(0, 24, rand4); // Deseneaza al patrulea rand.
    return afiseaza(); // Abia acum trimite noua imagine; nu trimite un ecran gol intre mesaje.
} 



// METODA: initializarePini - Activeaza ceasurile GPIOB/AFIO, pastreaza I2C1 neremapat si configureaza PB6/PB7 ca alternate function open-drain prin HAL. 
void Display::initializarePini() // Configureaza numai cei doi pini ai display-ului.
{ // configurarea GPIO prin HAL.
    __HAL_RCC_GPIOB_CLK_ENABLE(); // Activeaza ceasul portului B.
    __HAL_RCC_AFIO_CLK_ENABLE(); // Permite configurarea functiei alternative a perifericului.
    __HAL_AFIO_REMAP_I2C1_DISABLE(); // Pastreaza I2C1 pe PB6/PB7, nu pe pinii remapati.
    GPIO_InitTypeDef pini = {}; // Structura impusa de HAL, nu o structura proprie de logica.
    pini.Pin = GPIO_PIN_6 | GPIO_PIN_7; // Selecteaza PB6=SCL si PB7=SDA impreuna.
    pini.Mode = GPIO_MODE_AF_OD; // Selecteaza functia alternativa open-drain folosita de I2C.
    pini.Pull = GPIO_NOPULL; // Nu cere rezistente interne; pull-up-urile externe ale I2C trebuie verificate pe placa.
    pini.Speed = GPIO_SPEED_FREQ_HIGH; // Configureaza viteza de comutare a pinilor, nu frecventa magistralei.
    HAL_GPIO_Init(GPIOB, &pini); // Aplica aceasta configuratie pe portul B prin HAL.
}

// METODA: initializareI2C - Activeaza I2C1, completeaza handle-ul HAL pentru 100 kHz si adrese pe sapte biti, apoi aplica HAL_I2C_Init. Returneaza true la succes sau false cu InitializareI2CEsuata memorata; nu detecteaza OLED-ul.
bool Display::initializareI2C() // Pregateste perifericul I2C1 folosit exclusiv de OLED in acest modul.
{ // incepe configurarea handle-ului HAL.
    __HAL_RCC_I2C1_CLK_ENABLE(); // Activeaza ceasul perifericului I2C1.
    i2c.Instance = I2C1; // Selecteaza perifericul, fara scrieri manuale la adrese de registre.
    i2c.Init.ClockSpeed = VITEZA_I2C; // Cere 100 kHz, valoare numita in header.
    i2c.Init.DutyCycle = I2C_DUTYCYCLE_2; // Completeaza parametrul cerut de HAL.
    i2c.Init.OwnAddress1 = 0; // Nu folosim o adresa proprie a STM32 ca dispozitiv slave.
    i2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; // Selecteaza adresarea I2C pe sapte biti.
    i2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; // Nu folosim o a doua adresa proprie.
    i2c.Init.OwnAddress2 = 0; // Initializeaza si valoarea adresei proprii secundare.
    i2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE; // Dezactiveaza raspunsul la general-call.
    i2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE; // Lasa optiunea NoStretch dezactivata.
    
    if (HAL_I2C_Init(&i2c) != HAL_OK) // Verifica rezultatul configurarii magistralei.
    { // incepe tratarea configurarii esuate.
        setEroare(EroareDisplay::InitializareI2CEsuata); // Memoreaza eroarea de initializare, nu o eroare de Password.
        return false; // Opreste pornirea display-ului.
    } 

    return true; // Confirma configurarea I2C, nu si prezenta OLED-ului.
} 

// METODA: cautaOLED - Incearca adresele numite 0x3C si 0x3D, transformate in format HAL, si pastreaza adresa care raspunde. Returneaza true la primul ACK; altfel memoreaza DisplayFaraRaspuns si returneaza false.
bool Display::cautaOLED() // Incearca cele doua adrese definite explicit in header.
{ // detectarea adresei OLED.
    adresaHAL = uint16_t(ADRESA_OLED_PRINCIPALA * 2); // HAL cere adresa pe sapte biti deplasata cu un bit, echivalent cu inmultirea cu doi.
    
    if (HAL_I2C_IsDeviceReady(&i2c, adresaHAL, 1, TIMEOUT_I2C_MS) == HAL_OK) // Incearca prima adresa cu timeout finit.
    { // cazul adresei principale confirmate.
        return true; // Pastreaza adresa care a raspuns si termina cautarea.
    } 
    adresaHAL = uint16_t(ADRESA_OLED_ALTERNATIVA * 2); // Pregateste in format HAL a doua adresa posibila.
   
    if (HAL_I2C_IsDeviceReady(&i2c, adresaHAL, 1, TIMEOUT_I2C_MS) == HAL_OK) // Incearca si adresa alternativa.
    { // cazul adresei alternative confirmate.
        return true; // Pastreaza adresa alternativa si termina cautarea.
    } 
    setEroare(EroareDisplay::DisplayFaraRaspuns); // Nicio adresa nu a raspuns; poate fi alimentare, cablaj sau alt modul.
    return false; // Nu continuam initializarea fara un raspuns de la dispozitiv.
} 

// METODA: configureazaOLED - Construieste pachetul de comenzi numite pentru SSD1306 128x32: orientare, adresare, contrast initial si parametrii panoului. Il trimite prin transmite si returneaza rezultatul; nu porneste aici logica seifului.
bool Display::configureazaOLED() // Pregateste comenzile SSD1306 pentru un panou de 128x32.
{ // incepe configurarea controlerului OLED, nu a logicii seifului.
    uint8_t comenzi[] = { // Lista de comenzi foloseste numai numele definite in header.
        CONTROL_COMENZI, // Primul octet spune ca urmeaza comenzi.
        COMANDA_OPRIRE, // Opreste temporar panoul pe durata configurarii.
        COMANDA_CEAS, VALOARE_CEAS, // Configureaza ceasul intern al SSD1306.
        COMANDA_MULTIPLEX, MULTIPLEX_32_LINII, // Selecteaza cele 32 de linii ale display-ului.
        COMANDA_OFFSET, OFFSET_ZERO, // Nu deplaseaza imaginea pe verticala.
        COMANDA_LINIE_START, // Incepe imaginea de la prima linie.
        COMANDA_POMPA, POMPA_ACTIVA, // Activeaza pompa interna a modulului.
        COMANDA_ADRESARE, ADRESARE_ORIZONTALA, // Selecteaza organizarea transferului complet.
        COMANDA_ORIENTARE_X, // Configureaza orientarea pe orizontala.
        COMANDA_ORIENTARE_Y, // Configureaza orientarea pe verticala.
        COMANDA_CONFIG_COM, CONFIG_COM_32, // Selecteaza conexiunile COM pentru 128x32.
        COMANDA_CONTRAST, CONTRAST_MINIM, // Porneste cu contrast minim, ca preferinta initiala.
        COMANDA_PREINCARCARE, VALOARE_PREINCARCARE, // Configureaza intervalul de preincarcare.
        COMANDA_VCOMH, VALOARE_VCOMH, // Configureaza nivelul VCOMH ca in modelul partajat.
        COMANDA_AFISARE_RAM, // Foloseste imaginea din memoria OLED.
        COMANDA_NORMAL, // Afiseaza normal, fara inversare.
        COMANDA_OPRIRE_SCROLL // Nu deplaseaza automat imaginea.
    };
    return transmite(comenzi, uint16_t(sizeof comenzi)); // Trimite secventa; sizeof numara octetii tabloului.
} 

// METODA: transmite - Primeste un pachet intern si lungimea lui si il trimite prin HAL_I2C_Master_Transmit cu timeout de 100 ms. La esec retrage initializat si retine timeout/comenzi/imagine; la succes retine NicioEroare si returneaza true.
bool Display::transmite(uint8_t* date, uint16_t lungime) // Singura functie care transmite un pachet de comenzi sau pixeli.
{ // incepe transportul I2C.
    HAL_StatusTypeDef rezultat = HAL_I2C_Master_Transmit(&i2c, adresaHAL, date, lungime, TIMEOUT_I2C_MS); // Asteapta sincron transferul, cel mult timpul numit in header.
    
    if (rezultat != HAL_OK) // Verifica daca HAL a raportat o problema.
    { // deschide tratarea erorii de transport.
        initializat = false; // Cere reinitializare inainte de urmatoarele transmisii publice.
        
        if (rezultat == HAL_TIMEOUT) // Separa expirarea asteptarii de celelalte erori HAL.
        { // cazul timeout-ului.
            setEroare(EroareDisplay::TimeoutI2C); // Memoreaza eroarea de timp expirat.
        }
        
        else if (date[0] == CONTROL_COMENZI) // Prefixul arata daca pachetul continea comenzi.
        { // cazul unei comenzi netransmise.
            setEroare(EroareDisplay::TransferComenziEsuat); // Memoreaza esecul comenzilor SSD1306.
        } 
        
        else // Celalalt pachet folosit de clasa contine imaginea.
        { // cazul imaginii netransmise.
            setEroare(EroareDisplay::TransferImagineEsuat); // Memoreaza esecul transmiterii pixelilor.
        } 
        
        return false; // Metoda apelanta afla ca transferul nu s-a incheiat cu succes.
    }

    setEroare(EroareDisplay::NicioEroare); // Marcheaza transferul reusit.
    return true; // Confirma transferul, nu starea mecanica sau autorizarea seifului.
} 

// METODA: setEroare - Primeste o valoare EroareDisplay si o memoreaza in ultimaEroare, pentru consultarea prin getLastError. Nu afiseaza mesaje si nu efectueaza recuperare automata.
void Display::setEroare(EroareDisplay eroare) // Primeste o eroare de memorat, ca in exemplul lui Antonio.
{ // metoda de memorare.
    ultimaEroare = eroare; // Inlocuieste ultima eroare a acestui obiect.
}

// METODA: verificaInitializare - Returneaza false daca initializat este false sau true daca putem incerca o comanda de afisaj. Nu trimite pe I2C, nu reface initializarea si nu sterge bufferul ori imaginea vizibila.
bool Display::verificaInitializare() // Verifica pregatirea comunicatiei intr-un singur loc.
{ // verificarea inlocuitoare pentru conditiile repetate cu ready.
    if (initializat == false) // Daca OLED-ul nu a fost pregatit sau comunicatia a esuat, nu transmitem.
    { // cazul in care nu putem folosi I2C pentru afisaj.
        return false; // Opreste doar apelul curent; nu sterge bufferul si nu stinge ecranul.
    } 
    return true; // Permite metoda care vrea sa trimita date catre OLED.    
}

// METODA: coloanaCaracter - Primeste un caracter pregatit si o coloana interna 0..4 si returneaza masca celor opt pozitii verticale din font. Cauta litere/cifre/semne si returneaza zero pentru spatiu sau simbol nesuportat; nu deseneaza singura.
uint8_t Display::coloanaCaracter(char caracter, uint8_t coloana) const // Cauta o singura coloana din font.
{ // incepe alegerea caracterului.
    if (caracter >= 'A' && caracter <= 'Z') // Verifica daca este una dintre cele 26 de litere mari.
    { // cazul unei litere.
        return litere[caracter - 'A'][coloana]; // Transforma litera intr-un indice 0..25 si citeste coloana 0..4.
    }

    if (caracter >= '0' && caracter <= '9') // Verifica daca este una dintre cele zece cifre.
    { // cazul unei cifre.
        return cifre[caracter - '0'][coloana]; // Transforma cifra in indice 0..9 si citeste coloana.
    }
    
    switch (caracter) // Alege semnele folosite de machetele seifului.
    { // selectia semnelor.
    
    case '*': // Desenul asteriscului care mascheaza Password-ul.
    { // tabloul local al asteriscului.
        const uint8_t desen[] = {20, 8, 62, 8, 20}; // Cinci coloane, fiecare cu pixeli codificati pe biti.
        return desen[coloana]; // Intoarce numai coloana ceruta.
    }
    
    case '_': // Cursorul de introducere.
        return 64; // Bitul 6 formeaza o linie jos in caracter.
    
    case '-': // Marcaj pentru campuri necunoscute sau minus.
        return 8; // Bitul 3 formeaza o linie la mijloc.
    
    case ':': // Separatorul dintre minute si secunde.
        if (coloana == 2) return 36; // Aprinde doua puncte in coloana centrala.
        return 0; // Lasa goale celelalte coloane.
    
    case '.': // Separatorul optiunilor de meniu.
        if (coloana == 2) return 64; // Aprinde punctul de jos in coloana centrala.
        return 0; // Lasa goale celelalte coloane.
    
    case '/': // Separatorul datei sau al alternativelor.
        return uint8_t(64 / mastiPixeli[coloana]); // Muta cate un pixel pe diagonala, folosind valorile 1,2,4,8,16.
    
    case '#': // Eticheta tastei de luminozitate, fara procesarea tastei.
        if (coloana % 2 == 1) return 127; // Coloanele impare sunt pline.
        return 20; // Celelalte coloane au doua linii orizontale.
    
    case '?': // Simbol pentru informatii necunoscute.
    { // desenul semnului de intrebare.
        const uint8_t desen[] = {2, 1, 81, 9, 6}; // Defineste cele cinci coloane ale semnului.
        return desen[coloana]; // Returneaza coloana ceruta.
    } 
    
    default: // Trateaza spatiul sau un caracter nesuportat de font.
        return 0; // Foloseste o coloana goala, fara acces in afara tabelelor.
    } 
}

// METODA: deseneazaColoana - Primeste pozitia si un octet de font, verifica pe rand cei opt biti si apeleaza deseneazaPixel cu starea aprins/stins. Modifica o singura coloana in RAM, fara transmisie I2C.
void Display::deseneazaColoana(int x, int y, uint8_t valoare) // Deseneaza numai cei opt pixeli ai unei coloane de caracter.
{ // incepe parcurgerea coloanei.
    for (uint8_t linie = 0; linie < 8; linie++) // Parcurge cele opt pozitii verticale, cu un singur for simplu.
    { // prelucrarea unui pixel.
        bool aprins = false; // Presupune ca pixelul este stins.
        if ((valoare & mastiPixeli[linie]) != 0) // Verifica bitul corespunzator liniei.
        { // cazul unui bit aprins in font.
            aprins = true; // Cere aprinderea pixelului.
        }
        deseneazaPixel(x, y + linie, aprins); // Deseneaza si pixelii stinsi, ca litera noua sa o inlocuiasca corect pe cea veche.
    } 
} 


// METODA: alegeText - Primeste doua texte constante si returneaza adresa textului englezesc daca limbaEngleza=true, altfel a celui romanesc. Nu copiaza textul, nu aloca memorie si nu schimba limba.
const char* Display::alegeText(const char* romana, const char* engleza) const // Alege una dintre doua etichete constante.
{ // selectia limbii.
    if (limbaEngleza == true) // Verifica preferinta vizuala.
    { 
        return engleza; // Intoarce textul englezesc primit.
    }
    return romana; // In celalalt caz intoarce textul romanesc.
}

/*

    Respecta lungimea de 21 charactere in afisarea pe ecran, altfel functia nu este conforma cu SSD1306;

*/


// METODA: afiseazaPrincipal - Afiseaza starea, ora, data si bateria primite.
bool Display::afiseazaPrincipal(const char* stare, const char* ora, const char* data, bool baterieValida, uint8_t baterie)
{
    stergeBuffer();

    char titlu[19] = {};       // Lasa loc pentru 18 caractere si terminator, ca bateria sa incapa in dreapta.

    if (stare != nullptr)      // Verifica existenta textului de stare.
    {
        snprintf(titlu, sizeof titlu, "%s", stare); // Copiaza titlul cu limita cunoscuta, fara depasirea tabloului.
    }

    scrieText(0, 0, titlu); // Afiseaza exact starea furnizata de logica viitoare.
    deseneazaBaterie(baterieValida, baterie); // Deseneaza procentul furnizat de alimentare sau ?.
    scrieText(0, 8, ora); // Ora este text primit, nu un ceas calculat in aceasta clasa.
    scrieText(0, 16, data); // Data este text primit, fara calendar sau RTC.
    scrieText(0, 24, alegeText("Codul/cardul pt. deschide", "Code/card to unlock")); // Alege textul in functie de limba folosind denumirile cerute pentru cele doua cai de acces.
    return afiseaza();
}


// METODA: afiseazaPassword - Primeste lungimea 0..12, incercarile 0..3, vizibilitatea cursorului si starea alarmei; construieste asteriscurile si afiseaza macheta Password. Sub alarma, titlul devine AVERTIZARE si dispare randul cu instructiuni. Nu primeste parola reala si nu autentifica; refuza valori invalide sau returneaza rezultatul afisarii.
bool Display::afiseazaPassword(uint8_t lungime, uint8_t incercari, bool cursor, bool alarma)
{ 
    if (lungime > 12 || incercari > 3) // Protejeaza tabloul de asteriscuri si contractul de afisare.
    { 
        setEroare(EroareDisplay::ParametruInvalid); // Retine eroarea de date vizuale, nu Password incorect.
        return false; // Nu schimba imaginea veche.
    } 
    
    char masca[14] = {}; // Rezerva asteriscurile, cursorul si terminatorul zero.
    char randIncercari[22] = {}; // Rezerva un rand de 21 de caractere plus terminator.
    pregatestePassword(masca, lungime, cursor); // Construieste sirul mascat.
    snprintf(randIncercari, sizeof randIncercari, "%s: %u", alegeText("INCERCARI", "ATTEMPTS"), unsigned(incercari)); // Formateaza numarul de incercari.
    
    if (alarma == true) // Varianta cu alarma activa, conform diagramei.
    { 
        return afiseazaMesaj(
            alegeText("AVERTIZARE", "WARNING"),
            alegeText("Introducere cod:", "Enter code:"),
            masca,
            "" // Fara instructiuni *:STERGE #:LUMINA in modul alarma.
        );
    } 
    
    return afiseazaMesaj(
        alegeText("Introducere parola:", "Password input:"),
        masca,
        randIncercari,
        alegeText("*:STERGE #:LUMINA", "*:DELETE #:BRIGHT")
    );
} 

// METODA: modificaPassword - Primeste lungimea 0..12 si faza cursorului, pregateste noua masca si inlocuieste numai randul al doilea prin modificaRand. Pastreaza titlul si instructiunile; nu adauga sau sterge cifre reale dintr-o parola.
bool Display::modificaPassword(uint8_t lungime, bool cursor)
{
    if (lungime > 12) // Nu permite scrierea unui sir de peste 12 caractere mascate.
    { 
        setEroare(EroareDisplay::ParametruInvalid); // Memoreaza problema parametrului.
        return false; // Pastreaza imaginea anterioara.
    } 
    char masca[14] = {}; // Pregateste un sir gol suficient pentru masca si cursor.
    pregatestePassword(masca, lungime, cursor); // Creeaza noul desen al introducerii.
    return modificaRand(1, masca); // Schimba randul al doilea, pastrand titlul si celelalte informatii.
} 



// METODA: afiseazaPasswordIncorect - Primeste incercarile ramase 0..3, starea alarmei, lungimea introdusa si faza cursorului; afiseaza mesajul de cod incorect cu masca de asteriscuri. Sub alarma, titlul devine AVERTIZARE si se adauga un rand suplimentar. Nu scade contorul.
bool Display::afiseazaPasswordIncorect(uint8_t incercari, bool alarma, uint8_t lungime, bool cursor)
{ 
    if (incercari > 3 || lungime > 12) // Verifica ambele limite de contract.
    { 
        setEroare(EroareDisplay::ParametruInvalid); // Memoreaza eroarea parametrului, nu o noua greseala AUTH.
        return false; // Pastreaza imaginea anterioara.
    } 
    
    char masca[14] = {}; // Masca de asteriscuri pentru afisare.
    pregatestePassword(masca, lungime, cursor); // Construieste sirul mascat cu cursorul curent.
    
    char randIncercari[26] = {}; // "Mai aveti N incercari" + terminator.
    snprintf(randIncercari, sizeof randIncercari, "%s %u %s",
             alegeText("Mai aveti", "You have"),
             unsigned(incercari),
             alegeText("incercari", "attempts"));
    
    char randReincercati[24] = {}; // "Reincercati: ***" + terminator.
    snprintf(randReincercati, sizeof randReincercati, "%s: %s",
             alegeText("Reincercati", "Try again"),
             masca);
    
    if (alarma == true) // Varianta cu alarma activa, conform diagramei (4 randuri).
    { 
        return afiseazaMesaj(
            alegeText("AVERTIZARE", "WARNING"),
            alegeText("Cod incorect", "Wrong code"),
            randIncercari,
            randReincercati
        );
    } 
    
    return afiseazaMesaj(
        alegeText("COD INCORECT!", "INCORRECT CODE!"),
        randIncercari,
        randReincercati,
        ""
    );
} 

// METODA: afiseazaPasswordCorect - Afiseaza mesajul ca Password-ul a fost acceptat de modulul AUTH. Daca alarma este activa, adauga randul "Alarma dezactivata" (conform diagramei). Nu verifica parola si nu comanda servo.
bool Display::afiseazaPasswordCorect(bool alarma)
{ 
    if (alarma == true) // Varianta cu alarma activa, conform diagramei.
    { 
        return afiseazaMesaj(
            alegeText("COD CORECT", "CORRECT CODE"),
            alegeText("Alarma dezactivata", "Alarm deactivated"),
            "",
            ""
        );
    } 
    
    return afiseazaMesaj(alegeText("COD CORECT", "CORRECT CODE"), "", "", "");
} 


// METODA: afiseazaDeblocare - Afiseaza titlul "Se deschide seiful..." si o bara de 12 segmente care se umple progresiv: incepe cu 12 '-' si fiecare segment devine '#' pe rand. Fiecare cadru trimite imaginea completa; animatia dureaza ~780 ms (I2C ~50 ms/cadru + 15 ms delay). Nu comanda servo; returneaza succesul ultimei afisari.
bool Display::afiseazaDeblocare()
{ 
    const char* titlu = alegeText("Se deschide seiful...", "Safe is opening...");
    char bara[13] = {}; // 12 segmente + terminator '\0'.
    
    // Cadrul initial: toate segmentele goale.
    for (uint8_t i = 0; i < 12; i++)
    { 
        bara[i] = '-';
    } 
    bara[12] = '\0';
    
    if (afiseazaMesaj(titlu, bara, "", "") == false) // Trimite primul cadru (bara goala).
    { 
        return false; 
    } 
    
    // 12 cadre: umple cate un segment pe rand, de la stanga la dreapta.
    for (uint8_t segment = 0; segment < 12; segment++)
    { 
        bara[segment] = '#'; // Segmentul curent devine plin.
        scrieRand(1, bara); // Rescrie doar randul 1 (bara), titlul ramane neatins.
        if (afiseaza() == false) // Trimite noul cadru.
        { 
            return false; 
        } 
        HAL_Delay(15); // Pauza scurta intre cadre; I2C-ul ofera deja ~50 ms/cadru.
    } 
    
    return true; 
} 

// METODA: afiseazaDeblocat - Afiseaza confirmarea deblocarii si indicatiile pentru utilizator.
bool Display::afiseazaDeblocat()
{
    return afiseazaMesaj(
        alegeText("SEIF DESCHIS", "SAFE OPENED"),
        alegeText("[10sec]*->SETARI", "[10sec]*->SETTINGS"),
        alegeText("Inchideti usa ptr blocare", "Close door to lock"),
        ""
    );
}

// METODA: afiseazaIncuiere - Afiseaza incuierea in curs si asteptarea raspunsului CONTROL, apoi returneaza succesul afisarii. Nu porneste motorul si nu decide cand trebuie incuiat seiful.
bool Display::afiseazaIncuiere(const char* ora , const char* data ) // Prezinta comanda de incuiere in curs.
{ 
    return afiseazaMesaj(
        alegeText("SEIF INCHIS...", "SAFE CLOSED..."), 
        alegeText("Se blocheaza...", "Locking..."), 
        ora, 
        data); // Trimite numai textul si returneaza succesul comunicatiei.
} 

// METODA: afiseazaAlarma - Afiseaza starea de alarma activa: "AVERTIZARE" / "ALARMA PORNITA" / "Se asteapta cod/card". Este starea de intrare in modul alarma, inainte de prima interactiune. Cand activa=false, arata "ALARMA OPRITA" (rezerva). Nu controleaza buzzerul; returneaza succesul afisarii.
bool Display::afiseazaAlarma(bool activa)
{ 
    if (activa == true) // Starea de intrare in modul alarma, conform diagramei.
    { 
        return afiseazaMesaj(
            alegeText("AVERTIZARE", "WARNING"),
            alegeText("ALARMA PORNITA", "ALARM ACTIVE"),
            alegeText("Se asteapta cod/card", "Waiting for code/card"),
            ""
        );
    } 
    
    // Varianta rezerva: alarma oprita explicit (nu din diagrama, dar utila pentru reset).
    return afiseazaMesaj(
        alegeText("ALARMA OPRITA", "ALARM STOPPED"),
        "",
        "",
        ""
    );
} 

// METODA: afiseazaBlocare - primeste 0..300 de secunde si starea alarmei, afiseaza interfata de blocare sau avertizarea cu alarma, nu numara timpul si nu controleaza buzzerul.
bool Display::afiseazaBlocare(uint16_t secunde, bool alarma)
{
    if (secunde > 300)
    {
        setEroare(EroareDisplay::ParametruInvalid);
        return false;
    }

    uint16_t minute = secunde / 60;
    uint16_t restSecunde = secunde % 60;

    char timp[20] = {};
    snprintf(timp, sizeof timp, "%s%02u:%02u",
             alegeText("Asteptati: ", "Wait: "),
             unsigned(minute),
             unsigned(restSecunde));

    if (alarma == false)
    {
        return afiseazaMesaj(
            alegeText("SEIF BLOCAT", "SAFE LOCKED"),
            alegeText("Prea multe incercari", "Too many attempts"),
            timp,
            alegeText("Citire card", "Read card")
        );
    }

    return afiseazaMesaj(
        alegeText("AVERTIZARE SEIF BLOCAT", "WARNING SAFE LOCK"),
        alegeText("ALARMA PORNITA", "ALARM ACTIVE"),
        timp,
        alegeText("Apropiati cardul", "Present card")
    );
}





// METODA: afiseazaCitireRFID - Afiseaza mesajul de citire RFID si, numai daca transferul reuseste, asteapta 1000 ms prin HAL_Delay. Revine cu true dupa pauza, lasand mesajul pe ecran; nu citeste si nu autorizeaza RFID.
bool Display::afiseazaCitireRFID() // Afiseaza mesajul de asteptare cel putin o secunda, asa cum s-a cerut.
{ // afisarea mesajului RFID.
    bool succes = afiseazaMesaj(
        alegeText("Citire card RFID", "Reading RFID CARD"), 
        alegeText("Asteptati citirea acestuia...", "Please wait for reading..."),
        "",
        ""
    ); // Trimite mai intai imaginea, ca mesajul sa fie vizibil in timpul pauzei.
    
    if (succes == false) // Nu asteapta inutil daca afisarea a esuat.
    { // cazul transferului esuat.
        return false; // Pastreaza eroarea de comunicatie.
    } 
    HAL_Delay(AFISARE_RFID_MS); // Asteapta 1000 ms; blocheaza main-loop, dar nu citeste si nu autorizeaza RFID.
    return true; // Revine dupa o secunda; mesajul ramane pana cand apelantul cere alt ecran.
} 

// METODA: afiseazaRezultatRFID - Primeste acceptat=true/false si starea alarmei; afiseaza varianta corespunzatoare din diagrama. Sub alarma: CARD CORECT devine CARD CORECT + "Alarma dezactivata", iar CARD INCORECT primeste titlul AVERTIZARE. Fara alarma: cele doua variante simple. Returneaza succesul afisarii; rezultatul este decis de clasa din cititor_RFID.
bool Display::afiseazaRezultatRFID(bool acceptat, bool alarma)
{
    if (acceptat == true) // Card acceptat de cititorul RFID.
    { 
        if (alarma == true) // Varianta cu alarma activa (conform diagramei).
        { 
            return afiseazaMesaj(
                alegeText("CARD CORECT", "CARD ACCEPTED"),
                alegeText("Alarma dezactivata", "Alarm deactivated"),
                "",
                ""
            );
        } 
        return afiseazaMesaj(alegeText("CARD CORECT", "CARD ACCEPTED"), "", "", ""); 
    } 
    
    if (alarma == true) // Varianta cu alarma activa pentru card incorect (conform diagramei).
    { 
        return afiseazaMesaj(
            alegeText("AVERTIZARE", "WARNING"),
            alegeText("CARD INCORECT", "INVALID CARD"),
            alegeText("sau citire esuata", "OR READING FAILED"),
            ""
        );
    } 
    
    return afiseazaMesaj(
        alegeText("CARD INCORECT", "INVALID CARD"),
        alegeText("sau citire esuata", "OR READING FAILED"),
        alegeText("Reincercati", "TRY AGAIN"),
        ""
    ); 
} 

// METODA: afiseazaEroareRFID - Afiseaza o eroare tehnica de citire RFID si cere reapropierea lui, apoi returneaza succesul afisarii. Nu o transforma intr-o incercare Password gresita si nu reinitializeaza cititorul.
bool Display::afiseazaEroareRFID() // Prezinta distinct o eroare tehnica de citire RFID.
{ // metoda care afiseaza acest mesaj.
    return afiseazaMesaj(
        alegeText("EROARE CITIRE CARD", "CARD READ ERROR"), 
        alegeText("REAPROPIATI CARD", "PRESENT CARD AGAIN"), 
        "", 
        ""
    ); // Trimite numai textul si returneaza succesul comunicatiei.
}





// METODA: afiseazaSetari - Afiseaza meniul cu 1.Schimbare cod/card, 2.Limba, 3.Data/Ora si 4.Inapoi. Returneaza succesul afisarii; nu citeste optiunea apasata si nu deschide singura un submeniu.
bool Display::afiseazaSetari() // Deseneaza meniul principal, fara procesarea tastelor.
{ 
    return afiseazaMesaj(
        alegeText("SETARI", "SETTINGS"), 
        alegeText("1.Schimbare codul/cardul", "1.Set code/card"), 
        alegeText("2.LIMBA 3.DATA/ORA", "2.LANGUAGE 3.DATE/TIME"), 
        alegeText("4.INAPOI", "4.BACK")
    ); // Trimite numai textul si returneaza succesul comunicatiei.
} 




// METODA: afiseazaMeniuPasswordRFID - Afiseaza submeniul cu 1.Schimbare cod, 2.Schimbare card si 3.Inapoi, apoi returneaza succesul afisarii. Nu modifica parola, nu inroleaza RFID si nu interpreteaza tastele.
bool Display::afiseazaMeniuPasswordRFID() // Deseneaza submeniul schimbarii credentialelor.
{ 
    return afiseazaMesaj(
        alegeText("Codul/Cardul", "Code/Card"), 
        alegeText("1.Schimbare cod", "1.Change code"),
        alegeText("2.Schimbare card", "2.Change card"), 
        alegeText("3.INAPOI", "3.BACK")
    ); // Trimite numai textul si returneaza succesul comunicatiei.
} 


// METODA: afiseazaPasswordNou - Afiseaza introducerea sau repetarea unui cod de 12 cifre.
bool Display::afiseazaPasswordNou(uint8_t lungime, bool repetare, bool cursor)
{
    if (lungime > 12)
    {
        setEroare(EroareDisplay::ParametruInvalid);
        return false;
    }

    char masca[13] = {};

    for (uint8_t i = 0; i < 12; i++)
    {
       if (i < lungime)
        {
            masca[i] = '*';
        }
       else
        {
            masca[i] = 'x';
        }
    }

    if (cursor && lungime < 12)
    {
        masca[lungime] = '_';
    }

    masca[12] = '\0';

    if (repetare == false)
    {
        return afiseazaMesaj(
            alegeText("INTRODUCERE COD:", "ENTER CODE:"),
            "",
            alegeText("Codul format din 12", "12-digit code"),
            masca  
        );
    }

    return afiseazaMesaj(
        alegeText("INTRODUCERE COD:", "ENTER CODE: "),
        "",
        alegeText("Introduceti codul", "Enter code to verify"),
        masca
    );
}


// METODA: afiseazaPasswordDiferit - Afiseaza mesajul pentru cod gresit.
bool Display::afiseazaPasswordDiferit()
{
    return afiseazaMesaj(
        alegeText("INTRODUCERE COD:", "ENTER CODE:"),
        "",
        alegeText("Cod gresit,", "Wrong code,"),
        alegeText("reincercati", "try again")
    );
}

// METODA: afiseazaPasswordSalvat - Afiseaza confirmarea codului corect si salvat.
bool Display::afiseazaPasswordSalvat(bool succes)
{
    if (succes == true)
    {
        return afiseazaMesaj(
            alegeText("INTRODUCERE COD:", "ENTER CODE:"),
            "",
            alegeText("Cod corect", "Correct code"),
            alegeText("Cod salvat cu succes", "Code saved successfully")
        );
    }

    return afiseazaMesaj( ////trebuie sa mai pun o interfata in care sa afisez eroarea de salvare cod in schema
        alegeText("INTRODUCERE COD:", "ENTER CODE:"),
        "",
        alegeText("Eroare salvare cod", "Code save error"),
        ""
    );
}




// METODA: afiseazaMemorareRFID
bool Display::afiseazaMemorareRFID(bool seSalveaza)
{
    if (seSalveaza == true)
    {
        return afiseazaMesaj(
            alegeText("INTRODUCERE CARD:", "CARD ENROLLMENT:"),
            "",
            alegeText("Cardul se memoreaza", "Saving card"),
            alegeText("Asteptati...", "Please wait...")
        );
    }

    return afiseazaMesaj(
        alegeText("INTRODUCERE CARD:", "CARD ENROLLMENT:"),
        "",
        alegeText("Apropiati cardul de", "Present card to"),
        alegeText("cititorul RFID", "RFID reader")   
    );
}


// METODA: afiseazaRFIDSalvat
bool Display::afiseazaRFIDSalvat(bool succes)
{
    if (succes == true)
    {
        return afiseazaMesaj(
            alegeText("INTRODUCERE CARD:", "CARD ENROLLMENT:"),
            "",
            alegeText("Cardul s-a memorat", "Card saved"),
            alegeText("cu succes", "successfully")
        );
    }

    return afiseazaMesaj(
        alegeText("INTRODUCERE CARD:", "CARD ENROLLMENT:"),
        "",
        alegeText("Eroare memorare card", "Card save error"),
        alegeText("Incercati din nou", "Try again")
    );
}


// METODA: afiseazaEroareCitireRFID
bool Display::afiseazaEroareCitireRFID()
{
    return afiseazaMesaj(
        alegeText("INTRODUCERE CARD:", "CARD ENROLLMENT:"),
        "",
        alegeText("Eroare citire card", "Card reading error"),
        alegeText("Apropiati din nou cardul", "Present card again")
    );
}


// METODA: afiseazaMeniuLimba
bool Display::afiseazaMeniuLimba()
{
    return afiseazaMesaj(
        alegeText("LIMBA:", "LANGUAGE:"),
        "1. ROMANA",
        alegeText("2. ENGLEZA", "2. ENGLISH"),
        alegeText("3. INAPOI", "3. BACK")
    );
}


// METODA: afiseazaLimbaSchimbata
bool Display::afiseazaLimbaSchimbata()
{
    return afiseazaMesaj(
        alegeText("LIMBA:", "LANGUAGE:"),
        alegeText("Limba schimbata", "Language updated"),
        "",
        ""
    );
}




// METODA: afiseazaMeniuDataOra
bool Display::afiseazaMeniuDataOra()
{
    return afiseazaMesaj(
        alegeText("DATA SI ORA:", "DATE AND TIME:"),
        alegeText("1.DATA", "1.DATE"),
        alegeText("2.ORA", "2.TIME"),
        alegeText("3.INAPOI", "3.BACK")
    );
}

// METODA: afiseazaEditareData
bool Display::afiseazaEditareData(const char* data)
{
    return afiseazaMesaj(
        alegeText("DATA SI ORA:", "DATE AND TIME:"),
        "",
        alegeText("Data:", "Date:"),
        data
    );
}

// METODA: afiseazaEditareOra
bool Display::afiseazaEditareOra(const char* ora)
{
    return afiseazaMesaj(
        alegeText("DATA SI ORA:", "DATE AND TIME:"),
        "",
        alegeText("Ora:", "Time:"),
        ora
    );
}

// METODA: afiseazaDataOraSalvate
bool Display::afiseazaDataOraSalvate(bool succes)
{
    if (succes == true)
    {
        return afiseazaMesaj(
            alegeText("DATA SI ORA:", "DATE AND TIME:"),
            alegeText("Data si ora au fost", "Date and time"),
            alegeText("actualizate", "were updated"),
            ""
        );
    }

    return afiseazaMesaj(
        alegeText("DATA SI ORA:", "DATE AND TIME:"),
        alegeText("Eroare actualizare", "Update error"),
        alegeText("data si ora", "date and time"),
        ""
    );
}

// METODA: afiseazaEroare - Primeste textul unui detaliu si il afiseaza sub titlul Eroare sistem. Returneaza succesul afisarii; daca insusi OLED-ul nu comunica, mesajul nu poate fi garantat vizibil.
bool Display::afiseazaEroare(const char* detaliu)
{ 
    return afiseazaMesaj(alegeText("EROARE SISTEM", "SYSTEM ERROR"), detaliu, "", ""); // Deseneaza textul pe randul al doilea si returneaza succesul afisarii.
} 


// METODA: pregatestePassword - Completeaza tabloul primit cu lungime asteriscuri si adauga _ daca cursor=true si lungime este sub 12. Este apelata intern cu lungime validata si tablou initializat cu zero; nu primeste parola reala si nu transmite pe OLED.
void Display::pregatestePassword(char* text, uint8_t lungime, bool cursor)
{ 
    for (uint8_t index = 0; index < lungime; index++) // Scrie cate un asterisc pentru fiecare cifra raportata.
    { 
        text[index] = '*'; // Nu copiaza si nu cunoaste cifra reala a Password-ului.
    } 
    if (lungime < 12 && cursor == true) // Cursorul este permis numai daca mai exista o pozitie libera.
    { 
        text[lungime] = '_'; // Apelantul hotaraste daca aceasta faza a cursorului este vizibila.
    } 
} 


// METODA: deseneazaBaterie - Deseneaza in RAM conturul, borna si umplerea bateriei din procentul primit 0..100. Pentru valida=false sau procent peste 100 pune ?; nu citeste ADC, nu calculeaza procentul real si nu transmite separat.
void Display::deseneazaBaterie(bool valida, uint8_t procent)
{ 
    for (int x = 111; x <= 125; x++) // Parcurge latimea pictogramei.
    { 
        deseneazaPixel(x, 0); // Marginea de sus.
        deseneazaPixel(x, 6); // Marginea de jos.
    } 
    for (int y = 0; y <= 6; y++) // Parcurge inaltimea pictogramei.
    { 
        deseneazaPixel(111, y); // Marginea stanga.
        deseneazaPixel(125, y); // Marginea dreapta.
    } 
    deseneazaPixel(126, 2); // Primul pixel al bornei.
    deseneazaPixel(126, 3); // Centrul bornei.
    deseneazaPixel(126, 4); // Completeaza borna.
    if (valida == false || procent > 100) // Nu foloseste un procent necunoscut sau invalid.
    { 
        scrieText(115, 0, "?"); // Arata ca nivelul bateriei nu este cunoscut.
        return; // Nu inventeaza o incarcare si nu umple interiorul.
    } 
    int latimeUmplere = procent * 11 / 100; // Transforma procentul primit in 0..11 coloane de umplere.
    for (int x = 113; x < 113 + latimeUmplere; x++) // Parcurge numai interiorul care trebuie aprins.
    { 
        deseneazaPixel(x, 2); // Pixelul interior de sus.
        deseneazaPixel(x, 3); // Pixelul interior central.
        deseneazaPixel(x, 4); // Pixelul interior de jos.
    } 
} 


///////////////////////////////////

