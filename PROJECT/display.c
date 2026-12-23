#include "display.h"
#include "main.h"
extern SPI_HandleTypeDef hspi1;

/* Vertical 5x7 columns. The status screen only uses capitals and digits. */
static const uint8_t font[][5] = {
    {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
    {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},{8,8,8,8,8},{0,96,96,0,0},{0}
};

static bool send(GPIO_PinState dc, uint8_t *data, uint16_t n)
{
    HAL_GPIO_WritePin(GPIOA, OLED_DC_Pin, dc);
    HAL_GPIO_WritePin(GPIOA, SPI1_CSN_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, data, n, 5);
    HAL_GPIO_WritePin(GPIOA, SPI1_CSN_Pin, GPIO_PIN_SET);
    return status == HAL_OK;
}

bool Display_Line(unsigned page, const char *text)
{
    if (page > 7) return false;
    uint8_t pos[] = {(uint8_t)(0xb0u | page), 0x00, 0x10};
    uint8_t row[128] = {0};
    for (unsigned i = 0; i < 21 && text[i]; ++i) {
        char c = text[i];
        int glyph = c >= '0' && c <= '9' ? c-'0' :
                    c >= 'A' && c <= 'Z' ? c-'A'+10 :
                    c == '-' ? 36 : c == '.' ? 37 : 38;
        for (unsigned j = 0; j < 5; ++j) row[1+6*i+j] = font[glyph][j];
    }
    return send(GPIO_PIN_RESET, pos, sizeof pos) && send(GPIO_PIN_SET, row, sizeof row);
}

bool Display_Init(void)
{
    /* SSD1309, 128x64, four-wire SPI, page addressing. */
    HAL_GPIO_WritePin(GPIOA, OLED_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(GPIOA, OLED_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(20);
    uint8_t setup[] = {0xfd,0x12,0xae,0xd5,0x80,0xa8,0x3f,0xd3,0,0x40,0x20,2,
                       0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0x22,0xdb,0x34,0xa4,0xa6};
    if (!send(GPIO_PIN_RESET, setup, sizeof setup)) return false;
    for (unsigned i = 0; i < 8; ++i) if (!Display_Line(i, "")) return false;
    uint8_t on = 0xaf;
    return send(GPIO_PIN_RESET, &on, 1);
}
