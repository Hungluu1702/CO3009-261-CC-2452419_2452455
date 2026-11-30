#include "lcd.h"
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_RS  0x01
#define LCD_EN  0x04
#define LCD_BL  0x08

static void lcd_write_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t d = (nibble << 4) | LCD_BL | (rs ? LCD_RS : 0);
    uint8_t buf[2] = { (uint8_t)(d | LCD_EN), d };
    HAL_I2C_Master_Transmit(&hi2c1, LCD_I2C_ADDR << 1, buf, 2, 50);
}

static void lcd_write_byte(uint8_t byte, uint8_t rs) {
    lcd_write_nibble(byte >> 4, rs);
    lcd_write_nibble(byte & 0x0F, rs);
}

static void lcd_cmd(uint8_t cmd)   { lcd_write_byte(cmd, 0); }
static void lcd_data(uint8_t data) { lcd_write_byte(data, 1); }

void lcd_init(void) {
    HAL_Delay(50);
    lcd_write_nibble(0x03, 0); HAL_Delay(5);
    lcd_write_nibble(0x03, 0); HAL_Delay(1);
    lcd_write_nibble(0x03, 0); HAL_Delay(1);
    lcd_write_nibble(0x02, 0);    // switch to 4-bit mode
    lcd_cmd(0x28);                // 4-bit, 2 lines, 5x8 font
    lcd_cmd(0x08);                // display off
    lcd_clear();
    lcd_cmd(0x06);                // entry mode: move right
    lcd_cmd(0x0C);                // display on, cursor off
}

void lcd_clear(void) {
    lcd_cmd(0x01);
    HAL_Delay(2);                 // clear needs about 1.6 ms; rare call, so a short wait is acceptable
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    lcd_cmd((row == 0 ? 0x80 : 0xC0) + col);
}

void lcd_print(const char *str) {
    while (*str) lcd_data((uint8_t)*str++);
}

void lcd_print_int(int32_t value) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%ld", (long)value);
    lcd_print(buf);
}

void lcd_print_decimal1(int32_t tenths) {
    char buf[14];
    snprintf(buf, sizeof(buf), "%ld.%ld", (long)(tenths / 10), (long)(tenths % 10 < 0 ? -(tenths % 10) : tenths % 10));
    lcd_print(buf);
}
