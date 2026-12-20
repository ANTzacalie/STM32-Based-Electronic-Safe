
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define MAX_TASKS 10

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
