#include "Aplicatie.h"

// Intreruperea tine doar timpul. Toate task-urile ruleaza in contextul main.
extern "C" void SysTick_Handler(void)
{
    HAL_IncTick();
    scheduler_tick();
}


// Schedulerul apeleaza functii simple, fara parametri.
// Prin seif, cele trei functii ajung la aceeasi aplicatie. La nivel de fisier,
// static face numele seif accesibil doar in main.cpp.
static Aplicatie *seif;

// Cele trei functii sunt static pentru ca sunt folosite doar in main.cpp.
// Schedulerul le poate apela prin adresele primite la scheduler_add().
static void scanareTastatura()
{
    seif->keypad.update();
}

static void actualizareBuzzer()
{
    seif->buzz.update();
}

static void actualizareServo()
{
    seif->servo.update();
}

int main(void)
{
    HAL_Init();
    // Aici static rezerva memoria aplicatiei pe toata durata programului,
    // in afara stivei. Constructorii ruleaza o singura data, dupa HAL_Init().
    static Aplicatie app;
    seif = &app;

    scheduler_init();
    // Cele trei task-uri pot rula si in timpul transferurilor OLED si RFID.
    scheduler_add(scanareTastatura, 1, true);
    scheduler_add(actualizareBuzzer, 1, true);
    scheduler_add(actualizareServo, 10, true);

    app.servo.close();
    app.leds.stingeRosu();
    app.leds.stingeVerde();
    app.oled.begin();
    app.oled.luminozitateMedie();

    // Nu acceptam parola implicita daca incarcarea configuratiei a esuat.
    if (app.config_system.getLastError() != EroareSeif::NicioEroare)
    {
        app.oled.afiseazaEroare("Configuratie seif");
        while (true) scheduler_run();
    }

    app.actualizeazaOra();
    app.principal();
    if (app.config_system.este_blocat()) app.buzz.startPattern(100, 900);

    while (true)
    {
        scheduler_run();
        uint32_t acum = HAL_GetTick();
        char tasta = app.keypad.getKey();

        app.actualizeazaTimp(acum);
        if (app.afisareTemporara(acum)) continue;
        if (app.verificaRFID(acum))     continue;
        if (app.ecran == Ecran::Blocat) continue;

        app.proceseazaTasta(tasta, acum);
    }
}
