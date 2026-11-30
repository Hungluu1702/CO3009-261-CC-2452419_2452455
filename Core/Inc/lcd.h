#ifndef LCD_H
#define LCD_H

#include "main.h"

#define LCD_I2C_ADDR  0x21   // 7-bit address from the T10 scan (0x27 or 0x3F are common)

void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t row, uint8_t col);   // row 0..1, col 0..15
void lcd_print(const char *str);
void lcd_print_int(int32_t value);
void lcd_print_decimal1(int32_t tenths);         // 275 -> "27.5"

#endif
