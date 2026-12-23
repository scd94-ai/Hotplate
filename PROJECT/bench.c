#include "bench.h"
#include "main.h"
#include "display.h"
#include "inputs.h"
#include "ntc.h"
#include "probe.h"
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart1;
static Inputs inputs;
static bool pd, spi_ok;
static int raw = NO_ADC;
static char reading[22];
static char logline[160];
static unsigned pending, cursor;

/* The PCB may conduct through Q3 even with a low gate. Physically
   disconnect J5. There is deliberately no enable path in this binary. */
void Gate_Lock(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
    GPIO_InitTypeDef cfg = {.Pin=GPIO_PIN_13, .Mode=GPIO_MODE_OUTPUT_PP,
                            .Speed=GPIO_SPEED_FREQ_LOW, .Pull=GPIO_PULLDOWN};
    HAL_GPIO_Init(GPIOC, &cfg);
}

static unsigned encoder(void)
{
    return (GPIOA->IDR >> 14) & 3u;
}

static void measure(void)
{
    raw = Probe_Read();
    int t;
    if (raw == NO_ADC) snprintf(reading, sizeof reading, "PA13 NO ADC");
    else if (raw == ADC_FAULT) snprintf(reading, sizeof reading, "ADC FAULT");
    else if (Ntc_DeciC(raw, &t)) snprintf(reading, sizeof reading, "NTC %d.%d C", t/10, t%10);
    else snprintf(reading, sizeof reading, "NTC OUT OF RANGE");
}

static void line(unsigned page)
{
    char buf[22];
    switch (page) {
    case 0: snprintf(buf, sizeof buf, "HOTPLATE  BENCH"); break;
    case 1: snprintf(buf, sizeof buf, "J5 MUST BE UNPLUGGED"); break;
    case 2: snprintf(buf, sizeof buf, "PC13 LOW  PD %s", pd ? "ACK" : "MISS"); break;
    case 3: snprintf(buf, sizeof buf, "%s", reading); break;
    case 4:
        if (raw >= 0) snprintf(buf, sizeof buf, "PA0 RAW %u", (unsigned)raw);
        else snprintf(buf, sizeof buf, "TEMP UNAVAILABLE");
        break;
    case 5: snprintf(buf, sizeof buf, "ENC %d  AB %u%u", inputs.steps, inputs.ab>>1, inputs.ab&1u); break;
    case 6: snprintf(buf, sizeof buf, "S2 %u S3 %u", (unsigned)inputs.presses[0], (unsigned)inputs.presses[1]); break;
    default: snprintf(buf, sizeof buf, "PUSH %u KEYS %u", (unsigned)inputs.presses[2], (unsigned)inputs.stable);
    }
    spi_ok = Display_Line(page, buf);
}

static void report(void)
{
    if (pending) return;
    int n = snprintf(logline, sizeof logline,
        "BENCH J5-DISCONNECT PC13=LOW PD=%s SPI=%s ENC=%d AB=%u S2=%u S3=%u PUSH=%u KEYS=%u ADC=%d %s\r\n",
        pd ? "ACK" : "MISS", spi_ok ? "OK" : "ERR", inputs.steps, (unsigned)inputs.ab,
        (unsigned)inputs.presses[0], (unsigned)inputs.presses[1], (unsigned)inputs.presses[2],
        (unsigned)inputs.stable, raw, reading);
    if (n > 0 && (unsigned)n < sizeof logline) {
        pending = (unsigned)n;
        cursor = 0;
    }
}

void Bench_Init(void)
{
    Inputs_Init(&inputs, encoder());
    Probe_Init();
    measure();
    spi_ok = Display_Init();
}

void Bench_Poll(uint32_t now)
{
    static uint32_t sample, last_line, last_report, last_probe;
    static unsigned page;
    if (pending && __HAL_UART_GET_FLAG(&huart1, UART_FLAG_TXE)) {
        huart1.Instance->TDR = (uint8_t)logline[cursor++];
        --pending;
    }
    if (now == sample) return;
    sample = now;
    unsigned keys = (~GPIOB->IDR >> 3) & 7u;
    /* PB4 is S2, PB3 is S3, PB5 is the encoder push switch. */
    Inputs_Update(&inputs, now, ((keys & 1u)<<1) | ((keys & 2u)>>1) | (keys & 4u), encoder());
    if (now - last_probe >= 1000u) {
        last_probe = now;
        /* Address phase only. Never write power profiles or reset U2. */
        pd = HAL_I2C_IsDeviceReady(&hi2c1, 0x28u << 1, 1, 3) == HAL_OK;
    }
    if (now - last_report >= 500u) {
        last_report = now;
        HAL_GPIO_TogglePin(GPIOA, LED_Pin);
        measure();
        report();
    }
    /* Spread SPI work across polls so the encoder sees short edges. */
    if (spi_ok && now - last_line >= 15u) {
        last_line = now;
        line(page);
        page = (page + 1u) % 8u;
    }
}
