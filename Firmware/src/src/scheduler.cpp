
#include "scheduler.h"
#include "stm32f1xx_hal.h"

// Lista task-urilor;
// static tine lista, numarul de task-uri si contorul tick interne acestui
// fisier. Restul programului le gestioneaza prin functiile schedulerului.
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
bool scheduler_add(task_func_t task, uint32_t period, bool independent)
{
    if (task == nullptr || period == 0)
        return false;

    if (task_count >= MAX_TASKS)
        return false;

    tasks[task_count].task = task;
    tasks[task_count].period = period;
    // Prima executie devine scadenta dupa o perioada completa de la inregistrare.
    tasks[task_count].next_run = tick + period;
    tasks[task_count].independent = independent;
    tasks[task_count].running = false;

    task_count++;

    return true;
}

// Ambele moduri de executie folosesc aceleasi scadente. Un task deja servit
// in scheduler_yield() isi pastreaza noua scadenta cand revenim in scheduler_run().
// static pastreaza run_due ca functie interna. Din alte fisiere se
// apeleaza scheduler_run() sau scheduler_yield().
static void run_due(bool independentOnly)
{
    for (uint8_t i = 0; i < task_count; i++)
    {
        task_t &entry = tasks[i];
        // Un task poate apela la randul lui scheduler_yield(). Sarim peste
        // apelurile inca active, chiar daca intre timp a trecut perioada lor.
        if (entry.running || (independentOnly && !entry.independent))
            continue;

        // Un task anterior poate sa fi cedat executia pe durata mai multor tick-uri.
        const uint32_t now = tick;
        // Diferenta cu semn permite trecerea contorului prin zero, pentru
        // scadente aflate la mai putin de 2^31 tick-uri de momentul curent.
        if ((int32_t)(now - entry.next_run) >= 0)
        {
            // Daca am intarziat, pornim o singura data. Mai multe scanari
            // consecutive nu ar putea recupera starea trecuta a tastaturii.
            entry.next_run = now + entry.period;
            entry.running = true;
            entry.task();
            entry.running = false;
        }
    }
}

void scheduler_run(void)
{
    run_due(false);
}

void scheduler_yield(void)
{
    run_due(true);
}

// Masuram timpul cu HAL_GetTick(), disponibil si inainte de scheduler_init().
// Scaderea pe unsigned ramane valida si cand contorul revine la zero.
void scheduler_wait_ms(uint32_t duration)
{
    const uint32_t start = HAL_GetTick();
    uint32_t now = start;
    while (now - start < duration)
    {
        scheduler_yield();
        // WFI pune procesorul in repaus pana la o intrerupere, de obicei SysTick.
        // Daca un task a trecut deja in milisecunda urmatoare, reverificam timpul.
        if (HAL_GetTick() == now)
            __WFI();
        now = HAL_GetTick();
    }
    // Servim si task-urile devenite scadente la ultimul tick al asteptarii.
    scheduler_yield();
}
