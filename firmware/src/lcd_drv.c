#include "lcd_drv.h"
#include "mhscpu_i2c.h"
#include "delay.h"

#define BIT_EN (1U << 2)

static uint8_t _lcd_addr = 0;
static uint8_t _lcd_send(uint8_t data, uint8_t is_data);

void lcd_init(uint8_t lcd_addr)
{
	_lcd_addr = lcd_addr;
    _lcd_send(LCD_FUNCTIONSET | LCD_4BITMODE, 0);
    _lcd_send(LCD_FUNCTIONSET | LCD_4BITMODE | LCD_2LINE | LCD_5x8DOTS, 0);
    _lcd_send(LCD_DISPLAYCONTROL | LCD_DISPLAYON, 0);
    _lcd_send(LCD_CLEARDISPLAY, 0);
    _lcd_send(LCD_ENTRYMODESET | LCD_ENTRYLEFT, 0);
	lcd_clear();
}

void lcd_sendstring(const char *str) {
	while(*str && _lcd_send((uint8_t)(*str), 1)) {
        str++;
    }
}

void lcd_home(void) { _lcd_send(LCD_RETURNHOME, 0); }

void lcd_clear(void) { _lcd_send(LCD_CLEARDISPLAY, 0); }

void lcd_setcursor(uint8_t col, uint8_t row) { _lcd_send(LCD_SETDDRAMADDR | (col + (row ? 0x40 : 0x00)), 0); }

static uint8_t _lcd_send(uint8_t data, uint8_t is_data) {
	uint8_t base = is_data | LCD_BACKLIGHT;
	uint8_t up = data & 0xF0;
	uint8_t lo = (data << 4) & 0xF0;
	uint8_t buf[] = {
        up | base | BIT_EN,
        up | base,
        lo | base | BIT_EN,
        lo | base
    };
	I2C_SetTargetAddress(I2C0, _lcd_addr, I2C_TargetAddressMode_7bit);
    I2C_SendBytes(I2C0, buf, sizeof(buf), I2C_DataEndCondition_Stop);
	delay_ms(5);
    return 1; //TODO: fix
}
