#include <SDL3/SDL_main.h>
#include "GameEngine.h"


int main(int argc, char* argv[])
{
	GameEngine Game;
	Game.GameLoop();

    return 0;
}

