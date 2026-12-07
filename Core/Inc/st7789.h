#ifndef ST7789_H
#define ST7789_H

#include "main.h"
#include <stdint.h>

/* Ecran 2.0" 240x320 (portrait) */
#define ST7789_WIDTH   240
#define ST7789_HEIGHT  320

/* Mettre a 0 si les couleurs semblent inversees (negatif) */
#define ST7789_INVERT  1

/* Couleurs RGB565 */
#define ST7789_BLACK   0x0000
#define ST7789_WHITE   0xFFFF
#define ST7789_RED     0xF800
#define ST7789_GREEN   0x07E0
#define ST7789_BLUE    0x001F
#define ST7789_YELLOW  0xFFE0

void ST7789_Init(SPI_HandleTypeDef *hspi);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_FillScreen(uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawDigit(uint16_t x, uint16_t y, uint8_t digit, uint8_t scale,
                      uint16_t color, uint16_t bg);
void ST7789_DrawNumber(uint16_t x, uint16_t y, uint16_t value, uint8_t scale,
                       uint16_t color, uint16_t bg);

#endif /* ST7789_H */
