
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

/*
    CUM FUNCTIONEAZA ACEST SCHEDULER COOPERATIV:
    SysTick-la fiecare 1ms -> Contor tick++ -> scheduler_run() in main -> verifica si executa taskurile scadente;

    LISTA DE FUNCTIONARE ORIENTATIVA!
        Modul	        Mecanism 	    Perioadă orientativă

        Keypad	        Scheduler	    10–20 ms
        Battery	        Scheduler	    500–1000 ms
        Display_SSD1306	Scheduler	    50–100 ms sau la schimbări
        Cititor_RFID	Scheduler	    20–50 ms
        Safe(*)	        Scheduler	    10–20 ms
        Led	            Scheduler	    20–50 ms
        Buzzer	        Timer hardware	TON-Generare independentă de scheduler
        Servo	        PWM hardware	Generare independentă de scheduler
*/

#define MAX_TASKS 10 // Maximul necesar la acest moment;

// Functie executata de scheduler;
typedef void (*task_func_t)(void);

// Informatiile unui task;
typedef struct
{
    task_func_t task;
    uint32_t period;
    uint32_t next_run;
} task_t;

// Initializare scheduler;
void scheduler_init(void);

// Adaugare task;
// Returneaza false daca parametrii sunt invalizi sau nu mai exista loc.
bool scheduler_add(task_func_t task, uint32_t period);

// Actualizare timp (apelata la fiecare 1 ms);
void scheduler_tick(void);

// Executarea task-urilor programate;
void scheduler_run(void);

#endif
