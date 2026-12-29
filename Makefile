# Ensure convenience for the user. 
all: 
	gcc src/main.c src/chip8.c src/display.c src/menu.c -o chip8 -lmingw32 -lSDL2main -lSDL2

clean:
	del chip8.exe