# Ensure convenience for the user. 
all: 
	gcc src/main.c src/chip8.c src/display.c src/menu.c -o chip8 -lmingw32 -lSDL2main -lSDL2\include" -L"C:\SDL2\x86_64-w64-mingw32\lib" -lmingw32 -lSDL2main -lSDL2

clean:
	del chip8.exe