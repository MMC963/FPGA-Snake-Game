# Snake on FPGA (Nios V, VGA)

A one-player Snake game written in C for a Nios V (RISC-V) soft processor on a DE10-Lite FPGA board. It draws to a VGA monitor, reads the board's push buttons, and shows the score on the 7-segment displays. Built for UBC CPEN 211, Lab 9.

## How it plays
- KEY0 turns the snake left and KEY1 turns it right.
- The snake moves one pixel per timestep and grows, slowly at first, then faster each time it eats a food pellet.
- Hitting the white border, an obstacle or itself ends the game.
- Reaching a score of 9 wins and fills the screen green. The game then restarts.
- HEX0 shows the current score and HEX1 shows the high score.
- The timestep shortens by one tenth of the original after each pellet.

## How it works
- Pixels are read and written through the memory-mapped VGA buffer, and collisions are detected by reading the pixel colour at the next square.
- The snake body is stored in a circular buffer, so the tail can be erased without redrawing the screen.
- Screen size is set by one `DE10LITE` macro (160x120 on the DE10-Lite, 320x240 on CPUlator and the DE1-SoC).

## Run it
Compile with the course Makefile (`make COMPILE`, then `make RUN`) in the Nios V Command Shell. `vga.c` also runs in CPUlator (RISC-V DE1-SoC) after setting `DE10LITE` to 0.

## Demo
[Add a link to your demo video here.]

## Notes
The board address definitions at the top of `vga.c` come from the course starter code. The game logic is my own.
