#ifndef CHARACTER_H_
#define CHARACTER_H_

#pragma once

/*    Game Headers     */
#include "mainHeader.h"

/*    SDL lib includes   */
#include <SDL3/SDL.h>
#include <SDL3/SDL_scancode.h> // enum keyboard input code

/*    C/C++ standard lib */
#include <cstdint> // uint8_t
#include <string>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>  // Text rendering

#define CHARACTER_SPEED (float)0.1f;
#define FRAME_RATE 125'000'000LL // 125ms -> 8 FPS
 
namespace CharConfig{
	 inline constexpr std::uint8_t  spriteDirection = 4;
	 inline constexpr std::uint8_t  spriteFrames    = 7;
	 inline constexpr std::uint64_t frameRate       = (1000.0f / spriteFrames) * 1'000'000LL;
	 inline constexpr float         spriteHeight    = GameConfig::TILE_SIZE * 2.0f;
	 inline constexpr float         spriteWidth     = GameConfig::TILE_SIZE;
	 inline constexpr float         moveSpeed       = 3.5f;
} 
 
 // Enumeration for character direction sprite rendering
enum SpriteDirection : std::uint8_t{
	Bottom = 2,
	Top    = 1,
	Left   = 2,
	Right  = 3
};

struct InputMapping {
    SDL_Scancode scancode;
    float dx, dy;
    enum SpriteDirection direction;
};

// Define bindings once (could also be a member variable or global constant)
const InputMapping bindings[4] = {
    { SDL_SCANCODE_W,  0.0f, -1.0f, SpriteDirection::Top },
    { SDL_SCANCODE_S,  0.0f,  1.0f, SpriteDirection::Bottom },
    { SDL_SCANCODE_A, -1.0f,  0.0f, SpriteDirection::Left },
    { SDL_SCANCODE_D,  1.0f,  0.0f, SpriteDirection::Right }
};

 /*   Handle character entitie*/
class Character{
public:
	// 1. Character parameters
	std::string name;

	// 2. Rendering parameters
	bool visible = true;
	struct Animation{
		bool state  = false; // If character is standing do not animate. Although irrelevant when introducing idle animation
		bool moving = false;
		std::uint8_t direction = 3;
		std::uint8_t frame     = 0;		
		Uint64       frameUpdateTime = 0;
	} animation;
	
	// 3. SDL object parameters
	SDL_Texture* textTexture   = nullptr;
	SDL_Texture* spriteTexture = nullptr;
	SDL_Texture* ShadowTexture = nullptr;
	SDL_FRect    spriteSource{};
	SDL_FRect    textSource{};
	SDL_FRect    mapBounds{};
	
	SDL_FPoint   pos{};  // Screen X:Y pixel position
	SDL_FPoint   tile{}; // World X:Y tile position
	
	Character(std::string name, SDL_Renderer *renderer, SDL_Texture* spriteTexture);
	~Character(); 

	void renderCharacter(SDL_Renderer *renderer, const Camera &camera);
	void moveCharacter(const bool *key_states, float deltaTime);
	void setCoordinates(float x, float y);
};


#endif /* CHARACTER_H_ */

