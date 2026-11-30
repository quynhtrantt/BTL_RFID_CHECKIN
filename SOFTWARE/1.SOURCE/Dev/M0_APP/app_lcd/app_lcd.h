#ifndef APP_LCD_H
#define APP_LCD_H

#include <stdbool.h>
#include <stdint.h>

bool App_LCD_Init(void);
void UI_ShowMessage(const char *line1, const char *line2);
void UI_UpdateLine(uint8_t row, const char *text);


#endif
