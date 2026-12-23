#pragma once
#include <stdint.h>
enum {
    GPIO_PIN_13=8192, LED_Pin=256, OLED_RST_Pin=4, OLED_DC_Pin=8, SPI1_CSN_Pin=16,
    GPIO_MODE_OUTPUT_PP=1, GPIO_SPEED_FREQ_LOW=0, GPIO_PULLDOWN=2,
    HAL_OK=0, HAL_ERROR=1, UART_FLAG_TXE=1
};
typedef enum { GPIO_PIN_RESET, GPIO_PIN_SET } GPIO_PinState;
typedef int HAL_StatusTypeDef, SPI_HandleTypeDef, I2C_HandleTypeDef;
typedef struct { unsigned IDR, TDR; } Port;
extern Port a,b,c;
#define GPIOA (&a)
#define GPIOB (&b)
#define GPIOC (&c)
#define __HAL_RCC_GPIOC_CLK_ENABLE() ((void)0)
#define __HAL_UART_GET_FLAG(h,f) (1)
typedef struct { Port *Instance; } UART_HandleTypeDef;
typedef struct { int Pin, Mode, Speed, Pull; } GPIO_InitTypeDef;
void HAL_GPIO_Init(Port *, GPIO_InitTypeDef *);
void HAL_GPIO_WritePin(Port *, unsigned, GPIO_PinState);
void HAL_GPIO_TogglePin(Port *, unsigned);
void HAL_Delay(unsigned);
int HAL_SPI_Transmit(SPI_HandleTypeDef *, uint8_t *, uint16_t, unsigned);
int HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *, unsigned, unsigned, unsigned);
