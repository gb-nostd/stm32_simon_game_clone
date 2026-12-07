#include "st7789.h"

static SPI_HandleTypeDef *tft_spi;

#define CS_LOW()   HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET)
#define CS_HIGH()  HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET)
#define DC_CMD()   HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET)
#define DC_DATA()  HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET)
#define RST_LOW()  HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_RESET)
#define RST_HIGH() HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET)

static void write_cmd(uint8_t cmd)
{
    CS_LOW();
    DC_CMD();
    HAL_SPI_Transmit(tft_spi, &cmd, 1, HAL_MAX_DELAY);
    CS_HIGH();
}

static void write_data(const uint8_t *data, uint16_t len)
{
    CS_LOW();
    DC_DATA();
    HAL_SPI_Transmit(tft_spi, (uint8_t *)data, len, HAL_MAX_DELAY);
    CS_HIGH();
}

static void write_data8(uint8_t d)
{
    write_data(&d, 1);
}

static void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t buf[4];

    write_cmd(0x2A); /* CASET */
    buf[0] = x0 >> 8; buf[1] = x0 & 0xFF;
    buf[2] = x1 >> 8; buf[3] = x1 & 0xFF;
    write_data(buf, 4);

    write_cmd(0x2B); /* RASET */
    buf[0] = y0 >> 8; buf[1] = y0 & 0xFF;
    buf[2] = y1 >> 8; buf[3] = y1 & 0xFF;
    write_data(buf, 4);

    write_cmd(0x2C); /* RAMWR */
}

void ST7789_Init(SPI_HandleTypeDef *hspi)
{
    tft_spi = hspi;

    CS_HIGH();

    /* Reset materiel */
    RST_HIGH();
    HAL_Delay(10);
    RST_LOW();
    HAL_Delay(20);
    RST_HIGH();
    HAL_Delay(150);

    write_cmd(0x01);            /* SWRESET */
    HAL_Delay(150);

    write_cmd(0x11);            /* SLPOUT */
    HAL_Delay(120);

    write_cmd(0x3A);            /* COLMOD : 16 bits/pixel (RGB565) */
    write_data8(0x55);

    write_cmd(0x36);            /* MADCTL : orientation portrait, ordre RGB */
    write_data8(0x00);

#if ST7789_INVERT
    write_cmd(0x21);            /* INVON */
#else
    write_cmd(0x20);            /* INVOFF */
#endif

    write_cmd(0x13);            /* NORON */
    HAL_Delay(10);

    write_cmd(0x29);            /* DISPON */
    HAL_Delay(20);
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    static uint8_t line[ST7789_WIDTH * 2];
    uint16_t i;

    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;
    if (x + w > ST7789_WIDTH)  w = ST7789_WIDTH - x;
    if (y + h > ST7789_HEIGHT) h = ST7789_HEIGHT - y;

    for (i = 0; i < w; i++) {
        line[2 * i]     = color >> 8;
        line[2 * i + 1] = color & 0xFF;
    }

    set_window(x, y, x + w - 1, y + h - 1);

    CS_LOW();
    DC_DATA();
    for (i = 0; i < h; i++) {
        HAL_SPI_Transmit(tft_spi, line, w * 2, HAL_MAX_DELAY);
    }
    CS_HIGH();
}

void ST7789_FillScreen(uint16_t color)
{
    ST7789_FillRect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    uint8_t px[2] = { color >> 8, color & 0xFF };

    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT) return;

    set_window(x, y, x, y);
    write_data(px, 2);
}

/* Police 5x7 pour les chiffres : 7 lignes, 5 bits par ligne (bit 4 = colonne de gauche) */
static const uint8_t font_digits[10][7] = {
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* 2 */
    {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}  /* 9 */
};

/* Un chiffre : taille 5*scale x 7*scale pixels */
void ST7789_DrawDigit(uint16_t x, uint16_t y, uint8_t digit, uint8_t scale,
                      uint16_t color, uint16_t bg)
{
    if (digit > 9) return;

    ST7789_FillRect(x, y, 5 * scale, 7 * scale, bg);   /* efface la case */

    for (uint8_t row = 0; row < 7; row++) {
        for (uint8_t col = 0; col < 5; col++) {
            if (font_digits[digit][row] & (1 << (4 - col))) {
                ST7789_FillRect(x + col * scale, y + row * scale,
                                scale, scale, color);
            }
        }
    }
}

/* Nombre de 0 a 999. Efface toujours la place de 3 chiffres avant de dessiner. */
void ST7789_DrawNumber(uint16_t x, uint16_t y, uint16_t value, uint8_t scale,
                       uint16_t color, uint16_t bg)
{
    uint8_t digits[3];
    uint8_t n = 0;

    if (value > 999) value = 999;

    do {                                   /* extrait les chiffres (poids faible d'abord) */
        digits[n++] = value % 10;
        value /= 10;
    } while (value > 0);

    /* efface la zone max : 3 chiffres + 2 espaces de 1*scale */
    ST7789_FillRect(x, y, 3 * 6 * scale - scale, 7 * scale, bg);

    for (uint8_t i = 0; i < n; i++) {      /* dessine de gauche à droite */
        ST7789_DrawDigit(x + i * 6 * scale, y, digits[n - 1 - i], scale, color, bg);
    }
}
