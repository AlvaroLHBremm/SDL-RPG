#ifndef GAMEENGINE_H_
#define GAMEENGINE_H_

#pragma once // Prevents multiple inclusions

/*    Game Headers     */
#include "mainHeader.h"
#include "TileMap.h"
#include "GraphicUserInterface.h"
#include "character.h"

/*    SDL lib includes   */
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h> // enum keyboard input code
#include <SDL3_ttf/SDL_ttf.h>  // Text rendering
#include <SDL3/SDL_mouse.h>    // Self explanatory
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_log.h>

/*    C/C++ standard lib */
#include <cstdint> // uint8_t
#include <string>
#include <cmath>
#include <memory> // std::unique_ptr

#include <array>


namespace EngineConfig {
	inline constexpr const char*   SDL_WINDOW_TITLE = "My game window";
    inline constexpr std::uint16_t SDL_WINDOW_WIDTH  = 960;
    inline constexpr std::uint16_t SDL_WINDOW_HEIGHT = 630;
    inline constexpr std::uint8_t  TargetFPS = 50;
    inline constexpr std::uint8_t  MaxFPS = 255;  
    inline constexpr std::uint64_t delay = 150'000'000LL;
    inline constexpr const char*   placeholderMap ="assets/maps/map_03_grassland.map";
    
    inline constexpr const char*   debugCharacter ="assets/sprite_sheet.png";
}

constexpr std::array<int, 256> makeCharSheetTable() 
{
	std::array<int, 256> table{};
	table.fill(-1); // -1 means character not present in sheet

	table['a'] = 0;  table['b'] = 1;  table['c'] = 2;  table['d'] = 3;
	table['e'] = 4;  table['f'] = 5;  table['g'] = 6;  table['h'] = 7;
	table['i'] = 8;  table['j'] = 9;  table['k'] = 10; table['l'] = 11;
	table['m'] = 12; table['n'] = 13; table['o'] = 14; table['p'] = 15;
	table['q'] = 16; table['r'] = 17; table['s'] = 18; table['t'] = 19;
	table['u'] = 20; table['v'] = 21; table['w'] = 22; table['x'] = 23;
	table['y'] = 24; table['z'] = 25;

	return table;
}

inline constexpr auto charSheetTable = makeCharSheetTable();


class GameEngine
{
private:
	// --- SDL Objects ---
	SDL_Window     *SDL_window   = nullptr;
	SDL_Renderer   *SDL_renderer = nullptr;
	TTF_TextEngine *TTF_engine   = nullptr;
	SDL_Texture    *textSheet    = nullptr;

	// --- Game objects ---
	std::unique_ptr<Character> Player;
	std::unique_ptr<GraphicUserInterface> GUI;
	TileMap map;
	Camera camera;

	// --- Engine Variables ---
	int SCREEN_WIDTH;
	int SCREEN_HEIGHT;
	float SDL_FPS;
	Uint64 targetFrameDurationNS;

	// --- Structures ---
	struct GameEvents{
		bool running   = true;
		bool paused    = false;
		bool clickDown = false;
		bool reset     = false;
		bool UIFocus   = false;
		bool unlimitedFPS = false; 
	} gameEvents;

	struct Mouse{
		SDL_Cursor *cursor = nullptr;
		Uint64   lastClick = 0;
		SDL_FPoint pos  {0,0};
		SDL_FPoint last {0,0};
		bool holding = false;
		
		void destroyCursor(){if(this->cursor) SDL_DestroyCursor(this->cursor);}
	} mouse;

public:
	GameEngine(void);
	~GameEngine(void);

	bool  loadGameAssets(const std::string& path);
	float calculateDeltaTime(Uint64 &previousTime);
	int   GameLoop(void);
	
	int  renderGame          (float deltaTime);
	void updateGame          (float deltaTime);
	int  SDL_EventHandler    (float deltaTime);
	int  KeyboardInputHandler(float deltaTime);
	void GraphicInterfaceHandler(UIAction action, SDL_Event &SDL_event);	
	
	void setupDebugMenu();
	void renderDebugMenu();
	
};


#endif /* GAMEENGINE_H_ */
