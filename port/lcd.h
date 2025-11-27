#pragma once

#define COLOR_PIPE    0x05E0
#define COLOR_SKY_BLUE 0x57FF
#define COLOR_YELLOW 0xFFE0   // Bird color

void setPin(uint8_t pin);
void clrPin(uint8_t pin);

void ST7735_Reset();
void ST7735_Command(uint8_t com);
void ST7735_Data(uint8_t data);
void ST7735S_Init(void);
void ST7735S_SetAddrWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
// void fillScreen(uint16_t color);
// void drawPipe(uint8_t x);
// void erasePipe(uint8_t x);
// void drawBird(uint8_t y);
// void eraseBird(uint8_t y);