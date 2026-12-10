#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

/*******************************************************************************
 * This file provides address values that exist in the DE10-Lite Computer
 * This file also works for DE1-SoC, except change #define DE10LITE to 0
 ******************************************************************************/

#ifndef __SYSTEM_INFO__
#define __SYSTEM_INFO__
#include "address_map_niosv.h"
#define DE10LITE 1 // change to 0 for CPUlator or DE1-SoC, 1 for DE10-Lite

/* do not change anything after this line */

#if DE10LITE
 #define BOARD				"DE10-Lite"
 #define MAX_X		160
 #define MAX_Y		120
 #define YSHIFT		  8
#else
 #define MAX_X		320
 #define MAX_Y		240
 #define YSHIFT		  9
#endif


/* Memory */
#define SDRAM_BASE			0x00000000
#define SDRAM_END			0x03FFFFFF
#define FPGA_PIXEL_BUF_BASE		0x08000000
#define FPGA_PIXEL_BUF_END		0x0800FFFF
#define FPGA_CHAR_BASE			0x09000000
#define FPGA_CHAR_END			0x09001FFF

/* Devices */
#define LED_BASE			0xFF200000
#define LEDR_BASE			0xFF200000
#define HEX3_HEX0_BASE			0xFF200020
#define HEX5_HEX4_BASE			0xFF200030
#define SW_BASE				0xFF200040
#define KEY_BASE			0xFF200050
#define JP1_BASE			0xFF200060
#define ARDUINO_GPIO			0xFF200100
#define ARDUINO_RESET_N			0xFF200110
#define JTAG_UART_BASE			0xFF201000
#define TIMER_BASE			0xFF202000
#define TIMER_2_BASE			0xFF202020
#define MTIMER_BASE			0xFF202100
#define RGB_RESAMPLER_BASE    		0xFF203010
#define PIXEL_BUF_CTRL_BASE		0xFF203020
#define CHAR_BUF_CTRL_BASE		0xFF203030
#define ADC_BASE			0xFF204000
#define ACCELEROMETER_BASE		0xFF204020

/* Nios V memory-mapped registers */
#define MTIME_BASE             		0xFF202100

#endif


typedef uint16_t pixel_t;

volatile pixel_t *pVGA = (pixel_t *)FPGA_PIXEL_BUF_BASE;
volatile int *pKey = (volatile int *)KEY_BASE;
volatile int *HexR= (volatile int *)HEX3_HEX0_BASE;
volatile int *pKeyEdge = (volatile int *)(KEY_BASE + 0xC);
const pixel_t blk = 0x0000;
const pixel_t wht = 0xffff;
const pixel_t red = 0xf800;
const pixel_t grn = 0x07e0;
const pixel_t blu = 0x001f;

void delay( int N )
{
	for( int i=0; i<N; i++ ) 
		*pVGA; // read volatile memory location to waste time
}





/* STARTER CODE BELOW. FEEL FREE TO DELETE IT AND START OVER */

int highscore = 0;
const int digit[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };


void drawPixel( int y, int x, pixel_t colour )
{
	*(pVGA + (y<<YSHIFT) + x ) = colour;
}

pixel_t makePixel( uint8_t r8, uint8_t g8, uint8_t b8 )
{
	// inputs: 8b of each: red, green, blue
	const uint16_t r5 = (r8 & 0xf8)>>3; // keep 5b red
	const uint16_t g6 = (g8 & 0xfc)>>2; // keep 6b green
	const uint16_t b5 = (b8 & 0xf8)>>3; // keep 5b blue
	return (pixel_t)( (r5<<11) | (g6<<5) | b5 );
}

void rect( int y1, int y2, int x1, int x2, pixel_t c )
{
	for( int y=y1; y<y2; y++ )
		for( int x=x1; x<x2; x++ )
			drawPixel( y, x, c );	
}


void drawBorder(){
	rect(0,1,0,MAX_X,wht);
	rect(MAX_Y-1,MAX_Y,0,MAX_X,wht);
	rect(0,MAX_Y,0,1,wht);
	rect(0,MAX_Y,MAX_X-1,MAX_X,wht);
}

/* White obstacles, placed with fractions of the screen so they work on both boards.
   Collision treats white as deadly, and placefood() only accepts black squares. */
void drawObstacles(){
	rect(MAX_Y/4,   3*MAX_Y/4, 2*MAX_X/3, 2*MAX_X/3 + 2, wht);  // vertical wall on the right
	rect(MAX_Y/6,   MAX_Y/6 + 2, MAX_X/2, 5*MAX_X/6,      wht);  // horizontal bar near the top
	rect(4*MAX_Y/5, 4*MAX_Y/5 + 2, MAX_X/6, MAX_X/2,      wht);  // horizontal bar near the bottom
	rect(MAX_Y/3,   MAX_Y/3 + 6, MAX_X/6, MAX_X/6 + 6,    wht);  // small block on the left
}

#define MAX_LEN 2000
	
pixel_t colourof(int row, int column){
	pixel_t colour = *(pVGA +(row << YSHIFT) + column) ;
	return colour;
}

void placefood(){
	while(1){
		int randc = rand() % (MAX_X-2) + 1;
		int randr =rand() % (MAX_Y - 2) + 1;
		if (colourof(randr,randc) == blk){
			drawPixel(randr, randc, grn);
			break;
		}
	}
}

	
int buttonpressL(int prevdirection){
	if (prevdirection == 0){
		return 3;
	}
	else {
		return prevdirection - 1;
	}
}


void showScore( int score, int high )
{
	*HexR = digit[score] | (digit[high] << 8);   // HEX0 = score, HEX1 = high score
}
	
int buttonpressR (int prevdirection){
	if (prevdirection == 3){
		return 0;
	}
	else {
		return prevdirection + 1;
	}
}

int Movement(){
	int row = MAX_Y/2;
	int column = MAX_X/3;
	int direction = 0;   // 0 right, 1 down, 2 left, 3 up
	int score = 0;
	int step_delay = 200000;
	int originaldelay = 200000;
	int arrayr[MAX_LEN];
	int arrayc[MAX_LEN];
	int head = 1;        // next slot to write
	int tail = 0;        // oldest segment
	int length = 1;
	int boost = 0;       // fast-growth steps remaining
	int step = 0;

	arrayr[0] = row;
	arrayc[0] = column;
	drawPixel(row, column, red);
	*pKeyEdge = 3;       // clear stale presses

	while (1) {
		// 1. input
		int keys = *pKeyEdge;
		*pKeyEdge = keys;            // clear what we read
		if (keys & 1)      direction = buttonpressL(direction);
		else if (keys & 2) direction = buttonpressR(direction);

		// 2. next square
		if (direction == 0)      column++;
		else if (direction == 1) row++;
		else if (direction == 2) column--;
		else                     row--;

		// 3. decide whether the tail moves this step
		int erase;
		if (length < 10) {
			erase = 0;
		} 
		else if (boost > 0) {
			erase = 0;
			boost--;
		} 
		else {
			erase = (step % 2 == 0);
		}
		step++;

		if (erase) {
			drawPixel(arrayr[tail], arrayc[tail], blk);
			tail = (tail + 1) % MAX_LEN;
		} 
		else {
			length++;
		}

		// 4. collision (after the tail is erased)
		pixel_t c = colourof(row, column);
		if (c == wht || c == red) {
			break;
		}
		if (c == grn) {
			score++;
			step_delay -= (originaldelay /10);
			boost += 10 * score;
			showScore( score, highscore );
			placefood();
			
		}

		// 5. draw and store the head
		drawPixel(row, column, red);
		arrayr[head] = row;
		arrayc[head] = column;
		head = (head + 1) % MAX_LEN;
		if (score == 9) break;
		delay(step_delay);
	}
	return score;
}

void winani(){
	rect( 0, MAX_Y, 0, MAX_X, grn);
}



int main()
{

	printf( "start\n" );
	int score;
	while(1){
		rect( 0, MAX_Y, 0, MAX_X, blk );
		drawBorder();
		drawObstacles();
		placefood();
		showScore( 0, highscore ); 
		score = Movement();
		if (score == 9) {
			winani();
			showScore( score, highscore );
			delay(1000000);
		}
		else delay(1000000);
		if (score > highscore){
			highscore = score;
			showScore( score, highscore );
		}
	}
}