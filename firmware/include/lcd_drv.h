#ifndef __LCD_DRV_H__
#define __LCD_DRV_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "mhscpu.h"

#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME 0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_FUNCTIONSET 0x20
#define LCD_SETCGRAMADDR 0x40
#define LCD_SETDDRAMADDR 0x80
#define LCD_ENTRYRIGHT 0x00
#define LCD_ENTRYLEFT 0x02
#define LCD_DISPLAYON 0x04
#define LCD_DISPLAYOFF 0x00

#define LCD_8BITMODE 0x10
#define LCD_4BITMODE 0x00
#define LCD_2LINE 0x08
#define LCD_1LINE 0x00
#define LCD_5x10DOTS 0x04
#define LCD_5x8DOTS 0x00

#define LCD_BACKLIGHT 0x08
#define LCD_NOBACKLIGHT 0x00

void lcd_home(void);
void lcd_clear(void);
void lcd_init(uint8_t lcd_addr);
void lcd_sendstring(const char *str);
void lcd_setcursor(uint8_t col, uint8_t row);

#ifdef __cplusplus
}
#endif

#endif /* __LCD_DRV_H__ */
