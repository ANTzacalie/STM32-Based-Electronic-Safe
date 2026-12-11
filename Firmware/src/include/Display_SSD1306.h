#ifndef DISPLAY_H
#define DISPLAY_H

//librarie pentru microcontrolerul nostru STM32F103CBT
#include "stm32f1xx_hal.h"
#include <stdint.h>

//Trebuie grupata initializarea, memoria de pixeli, comunicatia si machetele OLED intr-o singura clasa 

enum class EroareDisplay : uint8_t //lista de erori cu valori pe un octet
{
    NicioEroare = 0,            //Operatia care actualizeaza ultima eroare a reusit; zero reprezinta lipsa erorilor
    Neinitializat,              //Obiectul Display a fost creat, dar initialiazarea prin begin() nu a avut loc inca
    InitializareI2CEsuata,      //HAL_I2C nu a reusit sa configureze I2C pentru comunicarea cu display-ul
                                //Verificare configurare I2C1 si a pinilor PB6/PB7, acest cod nu spune singur cauza exacta
    DisplayFaraRaspuns,         //Nu s-a primit raspuns de la OLED
                                //Diferite erori: fire conectate gresit, lipsa alimentarii, alta adrese sau o problema pe magistrala I2C
    TimeoutI2C,                 // A expirat timpul acordat unei transmisii HAL.
    TransferComenziEsuat,       //HAL nu a reusit sa trimita comenzile sau parametrii catre controlerul SSD1306.
                                //Se poate intampla la initializare, la schimbarea contrastului sau la selectarea paginii de pixeli.
    TransferImagineEsuat,       // HAL nu a putut trimite imaginea de pixeli.
    
                      
    ParametruInvalid // Un rand, o lungime Password sau o valoare de afisat nu este permisa.

};


class Display  
{
    public:  // apelare din main sau clasele celorlalti colegi
        // METODA 01: Display - Creeaza obiectul si pregateste in RAM o imagine goala, cu octetul de control I2C. Nu configureaza pinii si nu trimite nimic pe OLED; hardware-ul este pregatit ulterior prin begin.
        Display();      //constructor

        // METODA 02: begin - Configureaza PB6/PB7 si I2C1, asteapta stabilizarea, cauta adresa OLED, trimite configurarea 128x32, afiseaza un cadru gol si porneste panoul. Returneaza true la succes sau false la primul esec, cu eroarea memorata.
        bool begin();   // configurare PB6/PB7 si I2C prin HAL, detectare OLED si trimitere initilizare in SSD1306
        
        // METODA 04: esteInitializat - Returneaza valoarea lui initializat: true daca afisajul este pregatit pentru comunicatie, false inainte de pornire sau dupa un defect de transfer. Nu verifica din nou cablurile si nu spune daca panoul este aprins.
        bool esteInitializat() const; // Arata daca OLED-ul a fost initializat si nu a aparut o eroare de comunicatie.

        // METODA 05: setEnglish - Retine true pentru texte in engleza sau false pentru romana. Alegerea se aplica mesajelor cerute ulterior; metoda nu redeseneaza imediat ecranul si nu salveaza limba in Flash.
        void setEnglish(bool engleza); // Alege limba urmatoarelor texte; nu proceseaza taste sau meniuri.
        
        // METODA 06: stergeBuffer - Pune zero in cei 512 octeti ai imaginii din RAM si pastreaza prefixul I2C pentru pixeli. Nu trimite nimic: textul deja vizibil pe OLED ramane pana cand se apeleaza afiseaza.
        void stergeBuffer(); // Sterge doar imaginea din RAM, nu ecranul fizic.

        // METODA 07: stergeRand - Goleste in RAM numai cei 128 de octeti ai randului primit, numerotat 0..3, pastrand ceilalti trei randuri. Nu transmite pe OLED; pentru un rand invalid memoreaza ParametruInvalid si iese.
        void stergeRand(uint8_t rand); // Sterge doar randul 0, 1, 2 sau 3 din RAM.
        
        // METODA 08: deseneazaPixel - Primeste coordonatele x/y si starea aprins, gaseste octetul si bitul pixelului, apoi aprinde sau stinge numai acel bit in RAM. Ignora coordonatele din afara panoului si nu transmite pe I2C.
        void deseneazaPixel(int x, int y, bool aprins = true); // Modifica un pixel in buffer, fara transmisie I2C.

        // METODA 09: scrieCaracter - Primeste un caracter si pozitia lui, transforma literele mici in mari si deseneaza cinci coloane de font plus una libera. Inlocuieste si pixelii stinsi ai celulei de 6x8, fara actualizare fizica.
        void scrieCaracter(int x, int y, char caracter); // Deseneaza un singur caracter si spatiul lui liber.

        // METODA 10: scrieText - Parcurge sirul primit si apeleaza scrieCaracter pentru fiecare caracter, avansand cu sase pixeli. Se opreste la terminator sau marginea dreapta, ignora pointerul nul/originea invalida si modifica doar RAM-ul.
        void scrieText(int x, int y, const char* text); // Deseneaza textul in RAM, caracter cu caracter.

        // METODA 11: scrieRand - Primeste un rand 0..3 si un text, sterge numai acel rand din RAM si scrie noul text la inaltimea corespunzatoare. Nu afiseaza inca; pentru un rand invalid retine eroarea si iese.
        void scrieRand(uint8_t rand, const char* text); // Inlocuieste textul unui singur rand in RAM.

        // METODA: setLuminozitate - Primeste direct contrastul 0..255 si trimite numai comanda SSD1306 de contrast, dupa verificarea initializarii. Nu sterge si nu redeseneaza textul; returneaza succesul comunicatiei.
        bool setLuminozitate(uint8_t contrast); // Trimite direct contrastul 0..255.

        // METODA: luminozitateMinima - Apeleaza setLuminozitate cu valoarea numita CONTRAST_MINIM, adica 1, si returneaza rezultatul. Nu decide cand intra seiful in standby.
        bool luminozitateMinima(); // Cere valoarea minima aleasa pentru proiect.
        
        // METODA: luminozitateMedie - Apeleaza setLuminozitate cu valoarea CONTRAST_MEDIU, adica 128, si returneaza rezultatul. Nu citeste taste si nu modifica imaginea.
        bool luminozitateMedie(); // Cere valoarea medie aleasa pentru proiect.

         // METODA: luminozitateMaxima - Apeleaza setLuminozitate cu valoarea CONTRAST_MAXIM, adica 255, si returneaza rezultatul. Nu numara apasarile pe #.
        bool luminozitateMaxima(); // Cere valoarea maxima aleasa pentru proiect.

        // METODA: afiseaza - Verifica initializarea, selecteaza toate coloanele/paginile si trimite bufferul de 513 B: un octet de control plus 512 B de imagine. Returneaza succesul I2C si nu sterge imaginea dupa transmitere.
        bool afiseaza(); // Trimite imaginea din RAM; nu o sterge dupa transmitere.

        // METODA: modificaRand - Verifica randul 0..3, ii inlocuieste textul in RAM si trimite cadrul complet prin afiseaza. Continutul celorlalte trei randuri ramane la fel; returneaza false pentru rand invalid sau transfer esuat.
        bool modificaRand(uint8_t rand, const char* text); // Inlocuieste un rand si trimite noua imagine, pastrand celelalte randuri.
        
        // METODA: setPornit - Trimite comanda ON daca pornit=true sau OFF daca este false, dupa verificarea initializarii. Nu intrerupe alimentarea fizica si nu sterge bufferul imaginii; returneaza succesul transferului.
        bool setPornit(bool pornit); // Aprinde/stinge panoul fara sa stearga imaginea salvata in buffer.

        // METODA: afiseazaMesaj - Primeste patru texte, sterge bufferul din RAM, le deseneaza pe cele patru randuri si abia apoi trimite imaginea. Nu trimite un ecran gol intre mesaje si returneaza rezultatul afisarii.
        bool afiseazaMesaj(const char* rand1, const char* rand2, const char* rand3, const char* rand4); // Compune si afiseaza patru randuri.


        // METODA: afiseazaPrincipal - Afiseaza starea, ora, data si bateria primite; limiteaza titlul la 18 caractere pentru a lasa loc pictogramei. Nu calculeaza ora/procentul si nu detecteaza usa; returneaza succesul trimiterii cadrului.
        bool afiseazaPrincipal(const char* stare, const char* ora, const char* data, bool baterieValida, uint8_t baterie); // Primeste datele de afisat; nu le calculeaza.

        // METODA: afiseazaPassword - Primeste lungimea 0..12, incercarile 0..3 si vizibilitatea cursorului; construieste asteriscurile si afiseaza macheta Password. Nu primeste parola reala si nu autentifica; refuza valori invalide sau returneaza rezultatul afisarii.
        bool afiseazaPassword(uint8_t lungime, uint8_t incercari, bool cursor, bool alarma = false); // Arata asteriscurile si valorile primite, fara Password real.

        // METODA: modificaPassword - Primeste lungimea 0..12 si faza cursorului, pregateste noua masca si inlocuieste numai randul al doilea prin modificaRand. Pastreaza titlul si instructiunile; nu adauga sau sterge cifre reale dintr-o parola.
        
        bool modificaPassword(uint8_t lungime, bool cursor); // Inlocuieste numai randul asteriscurilor, pastrand titlul si instructiunile.
        // METODA: afiseazaPasswordIncorect - Primeste incercarile ramase 0..3 si afiseaza mesajul Password incorect, numarul si invitatia de reincercare. Nu scade contorul; refuza valori invalide sau returneaza succesul afisarii.
        
        bool afiseazaPasswordIncorect(uint8_t incercari, bool alarma = false, uint8_t lungime = 3, bool cursor = true); // Afiseaza incercarile primite, fara sa le scada.
        
        // METODA: afiseazaPasswordCorect - Afiseaza mesajul ca Password-ul a fost acceptat deja de modulul AUTH si returneaza succesul afisarii. Nu verifica parola si nu comanda servo.
        bool afiseazaPasswordCorect(bool alarma = false); // Afiseaza un rezultat AUTH deja confirmat din exterior.


        // METODA: afiseazaDeblocare - Deseneaza titlul si o bara de progres animata (12 segmente, ~780 ms blocante). Semnatura ramane neschimbata; nu comanda servo.
        bool afiseazaDeblocare(); // Arata comanda servo in curs cu bara animata; nu comanda motorul.
       
        // METODA: afiseazaDeblocat - Afiseaza confirmarea comenzii servo si adauga indicatia *:SETARI numai daca indicatieSetari=true. Nu masoara fereastra de zece secunde sau pozitia usii; returneaza succesul afisarii.
        bool afiseazaDeblocat(); // Arata confirmarea comenzii, nu o usa detectata prin senzor.

        // METODA: afiseazaIncuiere - Afiseaza incuierea in curs si asteptarea raspunsului CONTROL, apoi returneaza succesul afisarii. Nu porneste motorul si nu decide cand trebuie incuiat seiful.
        bool afiseazaIncuiere(const char* ora = "23:44", const char* data = "06/11/2026"); // Arata incuierea in curs, fara PWM.
        
        // METODA: afiseazaAlarma - Afiseaza starea de alarma activa: "AVERTIZARE" / "ALARMA PORNITA" / "Se asteapta cod/card". Este starea de intrare in modul alarma, inainte de prima interactiune a utilizatorului. Cand activa=false, arata "ALARMA OPRITA" (rezerva pentru reset explicit). Nu controleaza buzzerul; returneaza succesul afisarii.
        bool afiseazaAlarma(bool activa);

        // METODA: afiseazaBlocare - primeste 0..300 de secunde si starea alarmei, afiseaza interfata de blocare sau avertizarea cu alarma, nu numara timpul si nu controleaza buzzerul.
        bool afiseazaBlocare(uint16_t secunde, bool alarma); // Formateaza 0..300 s primite; nu numara timpul.

        


        // METODA: afiseazaCitireRFID - Afiseaza mesajul de citire RFID si, numai daca transferul reuseste, asteapta 1000 ms prin HAL_Delay. Revine cu true dupa pauza, lasand mesajul pe ecran; nu citeste si nu autorizeaza RFID.
        bool afiseazaCitireRFID(); // Afiseaza asteptarea RFID si pastreaza mesajul cel putin o secunda.
        
        // METODA: afiseazaRezultatRFID - Primeste acceptat=true/false si starea alarmei; afiseaza CARD CORECT (cu sau fara randul "Alarma dezactivata" sub alarma) sau varianta CARD INCORECT (cu titlu AVERTIZARE sub alarma). Returneaza succesul afisarii; rezultatul este decis de clasa din cititor_RFID.
        bool afiseazaRezultatRFID(bool acceptat, bool alarma = false);
       
        // METODA: afiseazaEroareRFID - Afiseaza o eroare tehnica de citire RFID si cere reapropierea lui, apoi returneaza succesul afisarii. Nu o transforma intr-o incercare Password gresita si nu reinitializeaza cititorul.
        bool afiseazaEroareRFID(); // Prezinta eroarea de citire RFID, distincta de un rezultat neautorizat.


        // METODA: afiseazaSetari - Afiseaza meniul cu 1.Schimbare cod/card, 2.Limba, 3.Data/Ora si 4.Inapoi. Returneaza succesul afisarii; nu citeste optiunea apasata si nu deschide singura un submeniu.
        bool afiseazaSetari(); // Deseneaza meniul principal, fara navigare.

        // METODA: afiseazaMeniuPasswordRFID - Afiseaza submeniul cu 1.Schimbare cod, 2.Schimbare card si 3.Inapoi, apoi returneaza succesul afisarii. Nu modifica parola, nu inroleaza RFID si nu interpreteaza tastele.
        bool afiseazaMeniuPasswordRFID(); // Deseneaza optiunile de schimbare Password/RFID.

        // METODA: afiseazaPasswordNou - Afiseaza introducerea sau repetarea unui cod de 12 cifre.
        bool afiseazaPasswordNou(uint8_t lungime, bool repetare, bool cursor); // Deseneaza introducerea sau repetarea Password-ului nou.

        // METODA: afiseazaPasswordDiferit - Afiseaza nepotrivirea celor doua Password-uri si solicitarea de reincercare, apoi returneaza succesul afisarii. Comparatia a fost facuta de logica viitoare, nu aici.
        bool afiseazaPasswordDiferit(); // Prezinta nepotrivirea decisa de alta clasa, fara sa compare Password-uri.
        
        // METODA: afiseazaPasswordSalvat - Primeste succes=true/false si afiseaza confirmarea salvarii Password-ului sau eroarea salvarii. Returneaza succesul afisarii, fara sa scrie sau sa verifice memoria Flash.
        bool afiseazaPasswordSalvat(bool succes); // Prezinta rezultatul salvarii, fara scriere Flash.

        // METODA: afiseazaMemorareRFID cere apropierea cardului sau afiseaza memorarea in curs. Nu controleaza cititorul RFID si nu salveaza cardul.
        bool afiseazaMemorareRFID(bool seSalveaza);

        // METODA: afiseazaRFIDSalvat - Afiseaza confirmarea memorarii reusite sau eroarea de memorare.
        bool afiseazaRFIDSalvat(bool succes);

        // METODA: afiseazaEroareCitireRFID - Afiseaza eroarea de citire si solicita apropierea din nou a cardului.
        bool afiseazaEroareCitireRFID();



        // METODA: afiseazaMeniuLimba - Afiseaza optiunile 1.Romana, 2.English si 3.Inapoi si returneaza succesul afisarii. Nu alege limba dupa taste; alegerea se transmite separat prin setEnglish.
        bool afiseazaMeniuLimba(); // Deseneaza lista limbilor.
        
        // METODA: afiseazaLimbaSchimbata - Afiseaza confirmarea in limba deja retinuta de setEnglish si returneaza succesul afisarii. Nu schimba singura preferinta si nu o salveaza dupa oprirea alimentarii.
        bool afiseazaLimbaSchimbata(); // Confirma vizual limba deja selectata prin setEnglish.

       
        // METODA: afiseazaMeniuDataOra - Afiseaza optiunile 1.Data, 2.Ora si 3.Inapoi, apoi returneaza succesul afisarii. Nu citeste taste si nu acceseaza RTC-ul.
        bool afiseazaMeniuDataOra(); // Deseneaza meniul pentru data si ora.
        
        // METODA: afiseazaEditareData - Primeste data ca text si o afiseaza sub titlul de modificare data, apoi returneaza succesul afisarii. Nu valideaza zile/luni, nu editeaza cifre si nu salveaza valoarea.
        bool afiseazaEditareData(const char* data); // Arata textul datei primit, fara calendar sau RTC.
        
        // METODA: afiseazaEditareOra - Primeste ora ca text, inclusiv eventualul cursor pregatit de apelant, si o afiseaza sub titlul de modificare ora. Returneaza succesul afisarii, fara sa numere secunde sau sa regleze RTC-ul.
        bool afiseazaEditareOra(const char* ora); // Arata textul orei primit, fara sa avanseze secundele.
        
        // METODA: afiseazaDataOraSalvate - Primeste succes=true/false si afiseaza data/ora actualizate sau eroare de reglare. Returneaza succesul afisarii; setarea si salvarea valorilor sunt efectuate de alt modul.
        bool afiseazaDataOraSalvate(bool succes); // Prezinta rezultatul reglarii efectuate de logica viitoare.



        // METODA: afiseazaEroare - Primeste textul unui detaliu si il afiseaza sub titlul Eroare sistem. Returneaza succesul afisarii; daca insusi OLED-ul nu comunica, mesajul nu poate fi garantat vizibil.
        bool afiseazaEroare(const char* detaliu); // Afiseaza o eroare daca OLED-ul mai poate comunica.




        //METODA  - getLastError: definitia este in src/Display.cpp, la acelasi numar
        EroareDisplay getLastError() const;  //returnareza printr-o valoare eroarea din lista EroareDisplay, fara pointer sau text. un OLED defect nu poate avertiza singur





    private:
        I2C_HandleTypeDef i2c = {};                                     //Pregateste handle-ul de configurare cerut de HAL, cu toate campurile initial zero
        uint16_t adresaHAL = 0; // Adresa dispozitivului, in formatul cerut de HAL, stabilita la detectare.
        
        bool initializat = false; // Inlocuieste numele ready; indica pregatirea comunicatiei, nu daca exista deja text pe ecran.
        bool limbaEngleza = false; // False inseamna texte in romana, true inseamna engleza.
        EroareDisplay ultimaEroare = EroareDisplay::Neinitializat; // Retine o valoare din lista de erori, fara pointer la text.

        uint8_t buffer[513] = {}; // Un octet de control I2C si 512 octeti pentru imagine.
        

        // Adresele si comenzile au nume proprii, ca sa nu fie ascunse in functii.
        static const uint8_t ADRESA_OLED_PRINCIPALA = 0x3C; // Prima adresa I2C incercata, pe sapte biti.
        static const uint8_t ADRESA_OLED_ALTERNATIVA = 0x3D; // A doua adresa I2C incercata.
        
        static const uint8_t CONTROL_COMENZI = 0x00; // Prefix SSD1306: octetii urmatori sunt comenzi si parametri.
        static const uint8_t COMANDA_OPRIRE = 0xAE; // Opreste afisarea panoului.
        static const uint8_t COMANDA_PORNIRE = 0xAF; // Porneste afisarea panoului.
        static const uint8_t COMANDA_CEAS = 0xD5; // Selecteaza configurarea ceasului intern OLED.
        static const uint8_t VALOARE_CEAS = 0x80; // Valoarea folosita pentru ceasul intern OLED.
        static const uint8_t COMANDA_MULTIPLEX = 0xA8; // Selecteaza numarul liniilor panoului.
        static const uint8_t MULTIPLEX_32_LINII = 0x1F; // Pentru 32 de linii se transmite 32-1.
        static const uint8_t COMANDA_OFFSET = 0xD3; // Selecteaza deplasarea verticala.
        static const uint8_t OFFSET_ZERO = 0x00; // Nu deplaseaza vertical imaginea.
        static const uint8_t COMANDA_LINIE_START = 0x40; // Incepe afisarea de la prima linie a memoriei.
        static const uint8_t COMANDA_POMPA = 0x8D; // Selecteaza pompa de sarcina a SSD1306.
        static const uint8_t POMPA_ACTIVA = 0x14; // Activeaza pompa interna a modulului OLED.
        static const uint8_t COMANDA_ADRESARE = 0x20; // Selecteaza modul de adresare a memoriei OLED.
        static const uint8_t ADRESARE_ORIZONTALA = 0x00; // Scrierea avanseaza prin coloane si apoi pagini.
        static const uint8_t COMANDA_ORIENTARE_X = 0xA1; // Stabileste orientarea segmentelor.
        static const uint8_t COMANDA_ORIENTARE_Y = 0xC8; // Stabileste sensul scanarii liniilor COM.
        static const uint8_t COMANDA_CONFIG_COM = 0xDA; // Selecteaza configuratia liniilor COM.
        static const uint8_t CONFIG_COM_32 = 0x02; // Configuratia folosita pentru panoul 128x32.
        static const uint8_t COMANDA_CONTRAST = 0x81; // Selecteaza valoarea contrastului OLED.
        static const uint8_t CONTRAST_MINIM = 1; // Contrastul minim folosit in proiect, fara oprirea panoului.
        static const uint8_t CONTRAST_MEDIU = 128; // Contrastul mediu folosit in proiect.
        static const uint8_t CONTRAST_MAXIM = 255; // Contrastul maxim.
        static const uint8_t COMANDA_PREINCARCARE = 0xD9; // Selecteaza intervalul de preincarcare.
        static const uint8_t VALOARE_PREINCARCARE = 0xF1; // Parametrul de preincarcare pentru modulul alimentat cu pompa interna.
        static const uint8_t COMANDA_VCOMH = 0xDB; // Selecteaza nivelul VCOMH.
        static const uint8_t VALOARE_VCOMH = 0x20; // Valoarea VCOMH folosita in modelul partajat.
        static const uint8_t COMANDA_AFISARE_RAM = 0xA4; // Afiseaza continutul memoriei, nu modul toti-pixelii-aprinsi.
        static const uint8_t COMANDA_NORMAL = 0xA6; // Foloseste pixeli normali, fara inversare.
        static const uint8_t COMANDA_OPRIRE_SCROLL = 0x2E; // Dezactiveaza deplasarea automata a imaginii.

        static const uint8_t CONTROL_PIXELI = 0x40; // Prefix SSD1306: octetii urmatori sunt pixeli.
        
        static const uint8_t COMANDA_COLOANE = 0x21; // Selecteaza prima si ultima coloana de transfer.
        static const uint8_t PRIMA_COLOANA = 0; // Transferul imaginii incepe din coloana zero.
        static const uint8_t ULTIMA_COLOANA = 127; // Ultima coloana a OLED-ului 128x32.
        static const uint8_t COMANDA_PAGINI = 0x22; // Selecteaza prima si ultima pagina de transfer.
        static const uint8_t PRIMA_PAGINA = 0; // Prima pagina de opt linii.
        static const uint8_t ULTIMA_PAGINA = 3; // A patra si ultima pagina de opt linii.
        
        
        static const uint16_t LATIME = 128; // Numarul coloanelor de pixeli.
        static const uint8_t INALTIME = 32; // Numarul liniilor de pixeli.

        static const uint16_t OCTETI_IMAGINE = 512; // Memoria imaginii: 128*32/8.
        static const uint16_t OCTETI_TRANSMISIE = 513; // Imaginea plus un octet de control I2C.
        static const uint32_t VITEZA_I2C = 100000; // Frecventa magistralei, in Hz.
        static const uint32_t TIMEOUT_I2C_MS = 100; // Limita de asteptare a unui transfer HAL, in milisecunde.
        static const uint32_t STABILIZARE_OLED_MS = 100; // Pauza de pornire pentru stabilizarea OLED-ului.

        static const uint32_t AFISARE_RFID_MS = 1000; // O secunda pentru mesajul de citire RFID cerut.

        static const uint8_t litere[26][5]; // Font constant pentru majusculele A..Z.
        static const uint8_t cifre[10][5]; // Font constant pentru cifrele 0..9.
        static const uint8_t mastiPixeli[8]; // Valorile 1,2,4,...128, pentru cei opt biti ai unui octet.

        // METODA: setEroare - Primeste o valoare EroareDisplay si o memoreaza in ultimaEroare, pentru consultarea prin getLastError. Nu afiseaza mesaje si nu efectueaza recuperare automata.
        void setEroare(EroareDisplay eroare); // Memoreaza simplu eroarea.

        // METODA: initializarePini - Activeaza ceasurile GPIOB/AFIO, pastreaza I2C1 neremapat si configureaza PB6/PB7 ca alternate function open-drain prin HAL. Nu configureaza pinii componentelor colegilor si nu returneaza o valoare.
        void initializarePini(); // Configureaza numai PB6 si PB7 pentru I2C1.

        // METODA: initializareI2C - Activeaza I2C1, completeaza handle-ul HAL pentru 100 kHz si adrese pe sapte biti, apoi aplica HAL_I2C_Init. Returneaza true la succes sau false cu InitializareI2CEsuata memorata; nu detecteaza OLED-ul.
        bool initializareI2C(); // Completeaza handle-ul si apeleaza HAL_I2C_Init.

        // METODA: cautaOLED - Incearca adresele numite 0x3C si 0x3D, transformate in format HAL, si pastreaza adresa care raspunde. Returneaza true la primul ACK; altfel memoreaza DisplayFaraRaspuns si returneaza false.
        bool cautaOLED(); // Incearca cele doua adrese numite mai sus.

        // METODA: configureazaOLED - Construieste pachetul de comenzi numite pentru SSD1306 128x32: orientare, adresare, contrast initial si parametrii panoului. Il trimite prin transmite si returneaza rezultatul; nu porneste aici logica seifului.
        bool configureazaOLED(); // Trimite secventa SSD1306 pentru 128x32.

        // METODA: transmite - Primeste un pachet intern si lungimea lui si il trimite prin HAL_I2C_Master_Transmit cu timeout de 100 ms. La esec retrage initializat si retine timeout/comenzi/imagine; la succes retine NicioEroare si returneaza true.
        bool transmite(uint8_t* date, uint16_t lungime); // Singurul loc care trimite un pachet prin HAL_I2C_Master_Transmit.

        // METODA: coloanaCaracter - Primeste un caracter pregatit si o coloana interna 0..4 si returneaza masca celor opt pozitii verticale din font. Cauta litere/cifre/semne si returneaza zero pentru spatiu sau simbol nesuportat; nu deseneaza singura.
        uint8_t coloanaCaracter(char caracter, uint8_t coloana) const; // Citeste cinci coloane de font, fara hardware.

        // METODA: deseneazaColoana - Primeste pozitia si un octet de font, verifica pe rand cei opt biti si apeleaza deseneazaPixel cu starea aprins/stins. Modifica o singura coloana in RAM, fara transmisie I2C.
        void deseneazaColoana(int x, int y, uint8_t valoare); // Deseneaza cei opt pixeli ai unei coloane de caracter.

        // METODA: verificaInitializare - Returneaza false daca initializat este false sau true daca putem incerca o comanda de afisaj. Nu trimite pe I2C, nu reface initializarea si nu sterge bufferul ori imaginea vizibila.
        bool verificaInitializare(); // Verifica daca putem trimite; nu sterge si nu modifica imaginea.
       
        // METODA: alegeText - Primeste doua texte constante si returneaza adresa textului englezesc daca limbaEngleza=true, altfel a celui romanesc. Nu copiaza textul, nu aloca memorie si nu schimba limba.
        const char* alegeText(const char* romana, const char* engleza) const; // Alege o eticheta dupa limba, fara navigare sau stocare.
       
        // METODA: deseneazaBaterie - Deseneaza in RAM conturul, borna si umplerea bateriei din procentul primit 0..100. Pentru valida=false sau procent peste 100 pune ?; nu citeste ADC, nu calculeaza procentul real si nu transmite separat.
        void deseneazaBaterie(bool valida, uint8_t procent); // Deseneaza numai pictograma bateriei din datele primite.

        // METODA: pregatestePassword - Completeaza tabloul primit cu lungime asteriscuri si adauga _ daca cursor=true si lungime este sub 12. Este apelata intern cu lungime validata si tablou initializat cu zero; nu primeste parola reala si nu transmite pe OLED.
        void pregatestePassword(char* text, uint8_t lungime, bool cursor); // Pregateste numai asteriscurile si cursorul, fara Password real.

};

#endif