#include "probe.h"
#include "main.h"

#if PA0_PROBE
/* STM32F042 RM0091 §13. ADC HAL is absent from this Cube export. */
static int ready;

static int wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t wanted)
{
    uint32_t start = HAL_GetTick();
    while ((*reg & mask) != wanted) {
        if (HAL_GetTick() - start >= 5u) return 0;
    }
    return 1;
}

void Probe_Init(void)
{
    ready = 0;
    GPIO_InitTypeDef pin = {.Pin=GPIO_PIN_0, .Mode=GPIO_MODE_ANALOG, .Pull=GPIO_NOPULL};
    HAL_GPIO_Init(GPIOA, &pin);
    RCC->APB2ENR |= RCC_APB2ENR_ADCEN;
    RCC->CR2 |= RCC_CR2_HSI14ON;
    if (!wait_for(&RCC->CR2, RCC_CR2_HSI14RDY, RCC_CR2_HSI14RDY)) return;
    ADC1->CFGR1 = 0;
    ADC1->CFGR2 = 0;
    ADC1->CR = ADC_CR_ADCAL;
    if (!wait_for(&ADC1->CR, ADC_CR_ADCAL, 0)) return;
    HAL_Delay(1);
    ADC1->SMPR = ADC_SMPR_SMP;
    ADC1->CHSELR = ADC_CHSELR_CHSEL0;
    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR = ADC_CR_ADEN;
    ready = wait_for(&ADC1->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY);
}

int Probe_Read(void)
{
    if (!ready) return ADC_FAULT;
    uint32_t sum = 0;
    for (unsigned i = 0; i < 8; ++i) {
        ADC1->CR |= ADC_CR_ADSTART;
        if (!wait_for(&ADC1->ISR, ADC_ISR_EOC, ADC_ISR_EOC)) {
            ready = 0;
            return ADC_FAULT;
        }
        sum += ADC1->DR;
    }
    return (int)((sum + 4u) / 8u);
}
#else
void Probe_Init(void) {}
int Probe_Read(void) { return NO_ADC; }
#endif
