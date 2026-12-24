
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

/*

    --- Scheduler cooperativ cu cedare voluntară a executiei --- 

    La fiecare 1 ms, SysTick actualizeaza timpul. 

    Task-urile ruleaza pe rand in main. 
    scheduler_run() verifica toate task-urile. 
    
    In timpul unei operatii mai lungi, scheduler_yield() permite doar task-urilor independente sa ruleze daca le-a venit randul.
    De exemplu, intre doua pachete OLED putem citi tastatura. 
    Dupa citire, executia continua in aceeasi metoda a display-ului, de la urmatorul pachet.

    LISTA DE FUNCTIONARE ORIENTATIVA!
        Modul	        Mecanism 	    Perioadă orientativă

        Keypad	        Scheduler	    1 ms pe rand, 4 ms pentru toate randurile
        Battery	        Scheduler	    1–10 ms
        Display_SSD1306	Scheduler	    50–100 ms sau la schimbări
        Cititor_RFID	Scheduler	    20–50 ms
        System(*)	        Scheduler	    10–20 ms
        Led	            Scheduler	    20–50 ms
        Buzzer	        Timer hardware	TON-Generare independentă de scheduler
        Servo	        PWM hardware	Generare independentă de scheduler
*/
//

#define MAX_TASKS 10 // Maximul necesar la acest moment;

// Functie executata de scheduler;
typedef void (*task_func_t)(void);

// Informatiile unui task;
typedef struct
{
    task_func_t task;
    uint32_t period;  // Intervalul dintre doua porniri, in milisecunde.
    uint32_t next_run; // Momentul de la care task-ul poate porni din nou.
    bool independent; // Permite rularea si cand alt task cedeaza executia.
    bool running;     // Ramane true pana cand apelul curent se incheie.
} task_t;

// Initializare scheduler;
void scheduler_init(void);

// Adaugare task;
// Returneaza false daca parametrii sunt invalizi sau nu mai exista loc.
// Doar task-urile scurte, fara acces la resursele operatiei in curs,
// pot fi marcate independente pentru a rula si in scheduler_yield().
bool scheduler_add(task_func_t task, uint32_t period, bool independent = false);

// Actualizare timp (apelata la fiecare 1 ms);
void scheduler_tick(void);

// Executarea task-urilor programate;
void scheduler_run(void);

// Verifica o singura data task-urile independente si revine la apelant.
// Se foloseste intre transferuri, cu intreruperile active, din contextul main.
void scheduler_yield(void);

// Apelantul asteapta durata ceruta. Intre timp pot rula task-urile independente.
// Folosim aceasta functie pentru stabilizarea hardware, cu SysTick activ.
void scheduler_wait_ms(uint32_t duration);

#endif
