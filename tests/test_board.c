#include "main.h"
#include "bench.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

Port a,b,c,serial;
SPI_HandleTypeDef hspi1;
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1 = {&serial};
static int locked, rows, toggles, probes, cs=1, dc, fail_spi;

void HAL_GPIO_WritePin(Port *port, unsigned pin, GPIO_PinState state)
{
    if (port == GPIOC) {
        assert(pin == GPIO_PIN_13 && state == GPIO_PIN_RESET);
        locked = 1;
    } else {
        assert(port == GPIOA);
        if (pin == SPI1_CSN_Pin) cs = state;
        else if (pin == OLED_DC_Pin) dc = state;
        else assert(pin == OLED_RST_Pin);
    }
}
void HAL_GPIO_Init(Port *port, GPIO_InitTypeDef *gpio)
{
    assert(locked && port==GPIOC && gpio->Pin==GPIO_PIN_13);
    assert(gpio->Mode==GPIO_MODE_OUTPUT_PP && gpio->Pull==GPIO_PULLDOWN);
}
void HAL_GPIO_TogglePin(Port *port, unsigned pin)
{
    assert(port==GPIOA && pin==LED_Pin);
    ++toggles;
}
void HAL_Delay(unsigned ms) { assert(ms<=20); }
int HAL_SPI_Transmit(SPI_HandleTypeDef *spi, uint8_t *data, uint16_t n, unsigned timeout)
{
    assert(spi==&hspi1 && data && !cs && timeout<=5);
    if (dc) { assert(n==128); ++rows; }
    return fail_spi ? HAL_ERROR : HAL_OK;
}
int HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *bus, unsigned addr, unsigned attempts, unsigned ms)
{
    assert(bus==&hi2c1 && addr==0x50 && attempts==1 && ms<=5);
    return ++probes == 1 ? HAL_OK : HAL_ERROR;
}

int main(void)
{
    char output[1024]={0};
    unsigned index=0;
    a.IDR=3u<<14;
    b.IDR=0x38;
    Gate_Lock();
    Bench_Init();
    for (unsigned tick=1;tick<=2300;++tick) {
        b.IDR=0x38;
        if (tick>=80 && tick<130) b.IDR &= ~16u;
        if (tick>=550 && tick<630) b.IDR &= ~40u;
        if (tick==1300) fail_spi=1;
        serial.TDR=0;
        Bench_Poll(tick);
        assert(locked && cs);
        if (serial.TDR) {
            assert(index+1<sizeof output);
            output[index++]=(char)serial.TDR;
        }
    }
    assert(rows>8 && probes==2 && toggles==4);
    assert(strstr(output,"S2=1 S3=0 PUSH=0"));
    assert(strstr(output,"S2=1 S3=1 PUSH=1"));
    assert(strstr(output,"ADC=-1 PA13 NO ADC"));
    assert(strstr(output,"PD=ACK SPI=OK") && strstr(output,"PD=MISS SPI=ERR"));
    puts("PASS: gate low, as-built lockout, controls, OLED, UART, I2C and SPI failure");
}
