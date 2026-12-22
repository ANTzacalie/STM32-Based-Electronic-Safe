/*
 * Keypad.cpp
 * ----------
 * Implementarea clasei Keypad (tastatura matriceala 4x3, STM32 HAL).
 * Vezi Keypad.h pentru descrierea principiului de functionare.
 */

#include "keypad.h"

namespace
{

// Pinii randurilor (iesiri), in ordinea R1, R2, R3, R4.
const uint16_t ROW_PINS[Keypad::KEYPAD_ROWS] =
{
    GPIO_PIN_8,   // R1 -> PB8
    GPIO_PIN_9,   // R2 -> PB9
    GPIO_PIN_10,  // R3 -> PB10
    GPIO_PIN_11   // R4 -> PB11
};

// Pinii coloanelor (intrari), in ordinea C1, C2, C3.
const uint16_t COL_PINS[Keypad::KEYPAD_COLS] =
{
    GPIO_PIN_12,  // C1 -> PB12
    GPIO_PIN_13,  // C2 -> PB13
    GPIO_PIN_14   // C3 -> PB14
};

// Toti pinii tastaturii sunt pe acelasi port.
GPIO_TypeDef* const KEYPAD_PORT = GPIOB;

// Harta tastelor: KEY_MAP[rand][coloana].
const char KEY_MAP[Keypad::KEYPAD_ROWS][Keypad::KEYPAD_COLS] =
{
    {'1', '2', '3'},  // R1
    {'4', '5', '6'},  // R2
    {'7', '8', '9'},  // R3
    {'*', '0', '#'}   // R4
};

} // namespace

Keypad::Keypad()
    : bufferHead_(0),
      bufferTail_(0),
      bufferCount_(0),
      lastRawKey_(KEYPAD_NO_KEY),
      stableKey_(KEYPAD_NO_KEY),
      lastChangeTimeMs_(0)
{
    for (uint8_t i = 0; i < KEYPAD_BUFFER_SIZE; ++i)
    {
        keyBuffer_[i] = KEYPAD_NO_KEY;
    }

    begin();
}

void Keypad::begin()
{
    // Ceasul portului B trebuie pornit inainte de configurarea pinilor.
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // Randurile: iesiri open-drain. Le punem pe HIGH (repaus) inainte de config
    // ca sa nu apara un puls fals pe LOW la initializare.
    for (uint8_t r = 0; r < KEYPAD_ROWS; ++r)
    {
        HAL_GPIO_WritePin(KEYPAD_PORT, ROW_PINS[r], GPIO_PIN_SET);
    }
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    for (uint8_t r = 0; r < KEYPAD_ROWS; ++r)
    {
        GPIO_InitStruct.Pin = ROW_PINS[r];
        HAL_GPIO_Init(KEYPAD_PORT, &GPIO_InitStruct);
    }

    // Coloanele: intrari cu pull-up intern (citesc HIGH cand nu e nimic apasat).
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    for (uint8_t c = 0; c < KEYPAD_COLS; ++c)
    {
        GPIO_InitStruct.Pin = COL_PINS[c];
        HAL_GPIO_Init(KEYPAD_PORT, &GPIO_InitStruct);
    }

    clearBuffer();
    lastRawKey_       = KEYPAD_NO_KEY;
    stableKey_        = KEYPAD_NO_KEY;
    randActiv = 0;
    tastaDetectata = KEYPAD_NO_KEY;
    lastChangeTimeMs_ = HAL_GetTick();
    HAL_GPIO_WritePin(KEYPAD_PORT, ROW_PINS[randActiv], GPIO_PIN_RESET);
}

// Citim randul selectat la apelul anterior. Intre apeluri procesorul
// poate executa celelalte task-uri, iar coloanele se stabilizeaza.
void Keypad::update()
{
    if (tastaDetectata == KEYPAD_NO_KEY)

  {
        for (uint8_t coloana = 0; coloana < KEYPAD_COLS; ++coloana)

      {
            if (HAL_GPIO_ReadPin(KEYPAD_PORT, COL_PINS[coloana]) == GPIO_PIN_RESET)

          {
                tastaDetectata = KEY_MAP[randActiv][coloana];
                break;
            }
        }
    }

    HAL_GPIO_WritePin(KEYPAD_PORT, ROW_PINS[randActiv], GPIO_PIN_SET);
    randActiv = (randActiv + 1) % KEYPAD_ROWS;
    HAL_GPIO_WritePin(KEYPAD_PORT, ROW_PINS[randActiv], GPIO_PIN_RESET);

    // Verificam stabilitatea tastei numai dupa citirea tuturor randurilor.
    if (randActiv != 0)

  {
        return;
    }

    const char raw = tastaDetectata;
    tastaDetectata = KEYPAD_NO_KEY;
    const uint32_t now = HAL_GetTick();
    // Citirea s-a schimbat fata de ultima data: repornim "cronometrul" de debounce.
    if (raw != lastRawKey_)
    {
        lastRawKey_       = raw;
        lastChangeTimeMs_ = now;
        return;
    }

    // Citirea e stabila de suficient timp si difera de starea confirmata.
    if ((now - lastChangeTimeMs_) >= KEYPAD_DEBOUNCE_MS && raw != stableKey_)
    {
        stableKey_ = raw;

        // Generam eveniment doar la APASARE (nu si la eliberare).
        if (raw != KEYPAD_NO_KEY)
        {
            pushKey(raw);
        }
    }
}

void Keypad::pushKey(char key)
{
    if (bufferCount_ >= KEYPAD_BUFFER_SIZE)
    {
        return; // buffer plin: ignoram tasta
    }
    keyBuffer_[bufferHead_] = key;
    bufferHead_ = (bufferHead_ + 1) % KEYPAD_BUFFER_SIZE;
    ++bufferCount_;
}

bool Keypad::hasKey() const
{
    return bufferCount_ > 0;
}

char Keypad::getKey()
{
    if (bufferCount_ == 0)
    {
        return KEYPAD_NO_KEY;
    }
    const char key = keyBuffer_[bufferTail_];
    bufferTail_ = (bufferTail_ + 1) % KEYPAD_BUFFER_SIZE;
    --bufferCount_;
    return key;
}

void Keypad::clearBuffer()
{
    bufferHead_  = 0;
    bufferTail_  = 0;
    bufferCount_ = 0;
}
