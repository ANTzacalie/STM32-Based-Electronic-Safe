
#include "scheduler.h"

// Lista task-urilor;
static task_t tasks[MAX_TASKS];

// Numarul task-urilor inregistrate;
static uint8_t task_count = 0;

// Contor incrementat din intrerupere;
static volatile uint32_t tick = 0;

// Initializare
void scheduler_init(void)
{
    task_count = 0;
    tick = 0;
}

// Apelata din SysTick_Handler la fiecare 1 ms;
void scheduler_tick(void)
{
    tick++;
}

// Adaugare task;
bool scheduler_add(task_func_t task, uint32_t period)
{
    if (task == nullptr || period == 0)
        return false;

    if (task_count >= MAX_TASKS)
        return false;

    tasks[task_count].task = task;
    tasks[task_count].period = period;
    tasks[task_count].next_run = tick + period;

    task_count++;

    return true;
}

// Executarea task-urilor;
void scheduler_run(void)
{
    uint32_t now = tick;

    for (uint8_t i = 0; i < task_count; i++)
    {
        if ((int32_t)(now - tasks[i].next_run) >= 0)
        {
            // Programam urmatoarea executie;
            tasks[i].next_run = now + tasks[i].period;

            // Executam task-ul;
            tasks[i].task();
        }
    }
}
