#include "lcd5110.h"
#include "spi.h"


#define LCD_DC_PIN 8
#define LCD_CE_PIN 9
#define LCD_RST_PIN 10

#define LCD_DC_CMD	PTA->PCOR = (1 << LCD_DC_PIN)
#define LCD_DC_DATA	PTA->PSOR = (1 << LCD_DC_PIN)

#define LCD_CE_LOW	PTA->PCOR = (1 << LCD_CE_PIN)
#define LCD_CE_HIGH	PTA->PSOR = (1 << LCD_CE_PIN)

uint8_t cursorX = 0;
uint8_t cursorY = 0;


uint8_t LCD5110_Init(void){
    SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK | SIM_SCGC5_PORTB_MASK;
	
		// RST pin configuration
		PORTB->PCR[10] = PORT_PCR_MUX(1);
		PTB->PDDR |= (1 << LCD_RST_PIN);
		PTB->PSOR = (1 << LCD_RST_PIN); 	// RST starts with high
    
		// DC and CE pin configuration
		PORTA->PCR[8] = PORT_PCR_MUX(1);
		PORTA->PCR[9] = PORT_PCR_MUX(1);
		PTA->PDDR |= (1 << LCD_DC_PIN) | (1 << LCD_CE_PIN);
		
		LCD_CE_HIGH; 	// CE starts with high
	
		PTB->PCOR = (1 << LCD_RST_PIN); 
    for(volatile int i=0; i<10000; i++); 
    PTB->PSOR = (1 << LCD_RST_PIN);
		
    spi_init(SPI_MODE_0, 1000000, SPI_SIDE_MASTER);
		
    LCD5110_sendCommand(0x21);
    LCD5110_sendCommand(0xBA);
    LCD5110_sendCommand(0x04);
    LCD5110_sendCommand(0x14); 
    LCD5110_sendCommand(0x20);
    LCD5110_sendCommand(0x0C); 
		
		LCD5110_clear();
		
		

    return 0;
}

void LCD5110_sendCommand(uint8_t cmd){
	LCD_DC_CMD;
	LCD_CE_LOW;
	spi_master_write(cmd);
	LCD_CE_HIGH;
}

void LCD5110_sendData(uint8_t data){
	LCD_DC_DATA;
	LCD_CE_LOW;
	spi_master_write(data);
	cursorX++;
	if(cursorX >= 84){
		cursorX = 0;
		cursorY++;
		if(cursorY >= 6){
			cursorY = 0;
		}
	}
	LCD_CE_HIGH;
}

void LCD5110_drawFrame(uint8_t frame[12][21]){			// draw 12x21 pixel frame
	uint8_t tempReg = 0;
	LCD5110_setCursor(0, 0);
	for(int i = 0; i < 6; i++){
		for(int j = 0; j < 21; j++){
			tempReg = (frame[2*i][j] & 0x0F) | (frame[2*i+1][j] << 4);
			LCD5110_sendData(tempReg);
			LCD5110_sendData(tempReg);
			LCD5110_sendData(tempReg);
			LCD5110_sendData(tempReg);
		}
	}
}

bool LCD5110_setCursor(uint8_t x, uint8_t y){
	if((x >= 84)|(y >= 6)){
		return false;
	}
	else{
		LCD5110_sendCommand((1<<7) | x);
		LCD5110_sendCommand((0x07 & y) | (1<<6));
		cursorX = x;
		cursorY = y;
		return true;
	}
}

void LCD5110_printCharacter(unsigned char c){
	if(c == '\n'){
		LCD5110_setCursor(0, (cursorY+1)%6);
	}
	else if((c < 0x20)|(c > 0x7f)){
		for (int i = 0; i < 5; i++){
			LCD5110_sendData(0x00);
		}
	}
	else{
		for (int i = 0; i < 5; i++){
			LCD5110_sendData(Default_Font[c - 0x20][i]);
		}
	}
	LCD5110_sendData(0x00);
	
}

void LCD5110_print(char c[]){
	int i = 0;
	while(c[i] != '\0'){
		LCD5110_printCharacter(c[i]);
		i++;
	}
}

void LCD5110_clear(void){
	LCD5110_setCursor(0, 0);
	for(int i = 0; i <= 510; i++){
		LCD5110_sendData(0x00);
	}
	LCD5110_setCursor(0, 0);
}