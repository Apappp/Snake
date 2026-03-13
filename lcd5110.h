#ifndef LCD5110_H
#define LCD5110_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "MKL05Z4.h"
#include "lcd5110_Font.h"

//const uint8_t Display_max_width = 84;
//const uint8_t Display_max_height = 48;

uint8_t LCD5110_Init(void);
	
void LCD5110_sendCommand(uint8_t cmd);

void LCD5110_sendData(uint8_t data);

void LCD5110_drawFrame(uint8_t frame[12][21]);

bool LCD5110_setCursor(uint8_t x, uint8_t y);

void LCD5110_printCharacter(unsigned char c);

void LCD5110_print(char c[]);

void LCD5110_clear(void);


#endif