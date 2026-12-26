#ifndef SSD1306_H
#define SSD1306_H

#include "main.hpp"

#define SSD1306_ADDR   (0x3C << 1)   // HAL wants the 8-bit address
#define SSD1306_W      128
#define SSD1306_H      64

void SSD1306_Init(I2C_HandleTypeDef *hi2c);
void SSD1306_Clear(void);
void SSD1306_Update(void);
void SSD1306_SetCursor(uint8_t x, uint8_t y);
void SSD1306_WriteChar(char c, uint8_t scale);
void SSD1306_WriteString(const char *s, uint8_t scale);
void SSD1306_WriteInt(int32_t value, uint8_t scale);
void SSD1306_WriteFloat(float value, uint8_t decimals, uint8_t scale);

#endif
