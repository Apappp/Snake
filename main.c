#include "MKL05Z4.h"
#include "frdm_bsp.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "lcd5110.h"
#include "ADC.h"

//volatile float time=0;		
volatile uint8_t time_OK=0;		

volatile uint8_t wynik_ok = 0;

// input joystick value
volatile uint16_t raw_X = 0;
volatile uint16_t raw_Y = 0;

const uint8_t clk_div = 10;

unsigned int seed;
uint8_t xPosApple = 15;
uint8_t yPosApple = 5;

bool game = false;
bool lost = false;
volatile uint8_t level = 1;

// menu
volatile uint8_t menuCursor = 0;
volatile uint8_t deathMenuCursor = 0;

enum direction {
	UP,
	RIGHT,
	DOWN,
	LEFT
};

enum speed {		// delay value set ingame
	SLOW = 1000,
	MEDIUM = 750,
	FAST = 500
};

enum direction currentDirection = RIGHT;

typedef struct{
	uint8_t xpos;
	uint8_t ypos;
} snakePart;

snakePart snake[250];
uint8_t snakeLength = 2;
uint8_t score = 0;

// Multiplexing 2-axis controller
volatile uint8_t current_measure_state = 0;

void ADC0_IRQHandler()
{   
    uint16_t temp_result = ADC0->R[0]; 

    if(current_measure_state == 1) 
    {
        raw_Y = temp_result;
        current_measure_state = 0; 
        // switch to x-axis
        ADC0->SC1[0] = ADC_SC1_AIEN_MASK | ADC_SC1_ADCH(10);
    }
    else 
    {
        raw_X = temp_result;
        current_measure_state = 1;
        // signal to the main loop
        wynik_ok = 1;
        // switch to x-axis
        ADC0->SC1[0] = ADC_SC1_AIEN_MASK | ADC_SC1_ADCH(11);
    }
}

void SysTick_Handler(void)		// systick timer used for generating random numbers
{ 
	time_OK=1;	
}

void snakeMove(void){			// updates snake position
	for(int i = snakeLength; i >0; i--){
		snake[i].xpos = snake[i-1].xpos;
		snake[i].ypos = snake[i-1].ypos;
	}
	if(currentDirection == RIGHT){
		if(snake[0].xpos >= 20){
			snake[0].xpos = 0;
		}
		else{
			snake[0].xpos++;
		}
	}
	if(currentDirection == LEFT) {
		if(snake[0].xpos == 0){
			snake[0].xpos = 20;
		}
		else{
			snake[0].xpos--;
		}
	}
	if(currentDirection == UP){
		if(snake[0].ypos >= 11){
			snake[0].ypos = 0;
		}
		else{
			snake[0].ypos++;
		}
	}
	if(currentDirection == DOWN) {
		if(snake[0].ypos == 0){
			snake[0].ypos = 11;
		}
		else{
			snake[0].ypos--;
		}
	}
}

void changeDirection(void){			// user inputs handling
	if(wynik_ok){
		if((raw_X >= 3000)&(currentDirection != LEFT)&(raw_Y > 1100)&(raw_Y < 2900)){
			currentDirection = RIGHT;
		}
		if((raw_X <= 1000)&(currentDirection != RIGHT)&(raw_Y > 1100)&(raw_Y < 2900)){
			currentDirection = LEFT;
		}
		if((raw_Y >= 3000)&(currentDirection != DOWN)&(raw_X > 1100)&(raw_X < 2900)){
			currentDirection = UP;
		}
		if((raw_Y <= 1000)&(currentDirection != UP)&(raw_X > 1100)&(raw_X < 2900)){
			currentDirection = DOWN;
		}
		wynik_ok = 0;
	}
}

void resetSnake(void){			// sets starting snake values
	for(int i = 0; i < snakeLength; i++){
		snake[i].xpos = 0; 
		snake[i].ypos = 0;
	}
	snake[0].xpos = 5;
	snake[0].ypos = 5;
	snakeLength = 2;
	currentDirection = RIGHT;
}

bool checkCollision(void){
	for(int i = 1; i < snakeLength; i++){
		if((snake[0].xpos == snake[i].xpos)&(snake[0].ypos == snake[i].ypos)){
			return true;
		}
	}
	if(level == 2){
		if((snake[0].xpos == 0)|(snake[0].xpos == 20)|(snake[0].ypos == 0)|(snake[0].ypos == 11)){
			return true;
		}
	}
	return false;
}

void updateApple(void){				// generates new position for the apple
	bool valid = false;
	while(!valid){
		valid = true;
		seed = SysTick->VAL;
		srand(seed);
		xPosApple = rand()%21;
		seed = SysTick->VAL;
		srand(seed);
		yPosApple = rand()%12;
		for(int i = 0; i < snakeLength; i++){
			if((snake[i].xpos == xPosApple)&(snake[i].ypos == yPosApple)){
				valid = false;
			}
		}
		if(level == 2){
			if((xPosApple == 0)|(xPosApple == 20)|(yPosApple == 0)|(yPosApple == 11)){
				valid = false;
			}
		}
	}
}

void checkAppleCollision(void){
	if((snake[0].xpos == xPosApple)&(snake[0].ypos == yPosApple)){
		snakeLength++;
		updateApple();
	}
}



int main (void) 
{
	ADC_Init();

	SysTick_Config(SystemCoreClock/clk_div );
	LCD5110_Init();
	// start 2-axis controller
  current_measure_state = 0;
  ADC0->SC1[0] = ADC_SC1_AIEN_MASK | ADC_SC1_ADCH(11);
	
	// game setup
	uint8_t frame[12][21];
	updateApple();
	snake[0].xpos = 5;
	snake[0].ypos = 5;

	enum speed speed = MEDIUM;
		
	while(1){
		if(game){		// game logic
			changeDirection();
			checkAppleCollision();
			snakeMove();
			if(checkCollision()){
				game = false;
				lost = true;
			}
			for(int i = 0; i < 12; i++){		// frame generation
				for(int j = 0; j < 21; j++){
					frame[i][j] = 0x00;
					for(int k = 0; k < snakeLength; k++){
						if(((j == snake[k].xpos)&&(i == snake[k].ypos))|(j == xPosApple)&(i == yPosApple)){
							frame[i][j] = 0xFF;
						}
						if(level == 2){
							if((j == 0)|(j == 20)|(i==0)|(i==11)){
								frame[i][j] = 0xFF;
							}
						}
					}
				}
			}
			LCD5110_drawFrame(frame);
			if(!game){
				DELAY(3000);
				LCD5110_clear();
				score = snakeLength;
			}		
			}
		
		else {
			
			if(!lost){		// main menu
				if(wynik_ok){
					if(raw_Y > 3500){
						(menuCursor == 2) ? menuCursor = 0 : menuCursor++;
						DELAY(1000);
					}
					if(raw_Y < 800){
						(menuCursor == 0) ? menuCursor = 2 : menuCursor--;
						DELAY(1000);
					}
					if(raw_X > 3500){
						switch(menuCursor){
							case 0:
								game = true;
								updateApple();
								break;
							case 1:
								(level == 2) ? level = 1 : level++;
								break;
							case 2:
								if(speed == FAST)
									speed = SLOW;
								else if(speed == SLOW)
									speed = MEDIUM;
								else if(speed == MEDIUM)
									speed = FAST;
								break;
						}
						DELAY(1000)
					}
				}
				LCD5110_print("--- Snake ---\n");
				(menuCursor == 0) ? LCD5110_print(">") : LCD5110_print(" ");
				LCD5110_print("Play\n");
				(menuCursor == 1) ? LCD5110_print(">") : LCD5110_print(" ");
				LCD5110_print("Level: ");
				if(level == 1)
					LCD5110_print("1");
				else if(level == 2)
					LCD5110_print("2");
				LCD5110_print("\n");
				(menuCursor == 2) ? LCD5110_print(">") : LCD5110_print(" ");
				LCD5110_print("Speed: ");
				if(speed == SLOW)
					LCD5110_print("Slow");
				else if(speed == MEDIUM)
					LCD5110_print("Norm");
				else if(speed == FAST)
					LCD5110_print("Fast");
				LCD5110_print("\n\n\n");
			}
			else{					// death menu
				LCD5110_print("\nGAME OVER!\n");
				(deathMenuCursor == 0) ? LCD5110_print(">") : LCD5110_print(" ");
				LCD5110_print("Play again\n");
				(deathMenuCursor == 1) ? LCD5110_print(">") : LCD5110_print(" ");
				LCD5110_print("Main menu\n\n");
				char scoreStr[3];
				sprintf(scoreStr, "%d", score);
				LCD5110_print("Score: ");
				LCD5110_print(scoreStr);
				LCD5110_print("\n");
				
				resetSnake();
				
				if(wynik_ok){
					if((raw_Y > 3500)|(raw_Y < 800)){
						deathMenuCursor = !deathMenuCursor;
						DELAY(1000);
					}
					if(raw_X > 3500){
						switch(deathMenuCursor){
							case 0:
								game = true;
								updateApple();
								break;
							case 1:
								lost = false;
								LCD5110_clear();
								deathMenuCursor = 0;
								break;
						}
						DELAY(2000);
					}
				}
				
			}
		}
		DELAY(speed);
	}
	return 0;
}




