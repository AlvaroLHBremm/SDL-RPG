#ifndef GRAPHICUSERINTERFACE_H_
#define GRAPHICUSERINTERFACE_H_

/*    Game Constants     */
#include "mainHeader.h"

#pragma  once
#include <SDL3/SDL.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_ttf/SDL_ttf.h>  // Text rendering
#include <SDL3/SDL_video.h>    // SDL_GetWindowSize()
#include <SDL3_image/SDL_image.h>

#include <cstdint> // uint8_t
#include <string>
#include <vector>
#include <memory> // unique_ptr
#include <utility> // <utility> is needed for std::move;

//#include <filesystem>
class Character;
/////////////////////////////////////////////////////////////////////////////////////////////////////////


namespace GUI_Config{
	inline constexpr float buttonWidth  = 100.0f;
	inline constexpr float buttonHeight = 30.0f;
	inline constexpr const char* playerMarkerPath = "assets/PlayerMarker.png";
	inline constexpr const char* minimapFramePath = "assets/minimapFrame.png";
	inline constexpr const char* buttonTemplate   = "assets/buttonTemplate.png";
}

enum class UIAction : std::uint8_t {
    None  = 0,
    Reset = 1,
    Quit  = 2,
    Debug = 3,
    switchMinimap
};

class UIElement {
private:
	bool visible = true;
	bool interaction = true;
	SDL_FRect bounds{0,0,0,0};
public:
    virtual ~UIElement() = default;

    virtual void render(SDL_Renderer* renderer) = 0;
    virtual bool handleClick(float x, float y)  = 0;
};


class Button{
public:
	bool visible     = true;
	bool buttonDown  = false;
	bool buttonHover = false;
	
	UIAction     action;
	std::string  text;
	SDL_Texture* textTexture = nullptr;
	SDL_Texture* texture     = nullptr;
	SDL_FRect    bounds{};
	SDL_FRect    destiny{};
	//SDL_Sprite marker;
	//std::function<void()> onClick;

	Button(SDL_FRect bounds, const char* label, UIAction action):
		text(label), action(action), bounds(bounds){}
	~Button(){
		if(!this->textTexture) SDL_DestroyTexture(textTexture);
		if(!this->texture)     SDL_DestroyTexture(texture);
	}
	
	Button(const Button&) = delete;
	Button& operator=(const Button&) = delete;
};




class GraphicUserInterface{
private:
	// Renderer and TextEngine owned by GameEngine
	SDL_Renderer*   SDL_renderer = nullptr;
	TTF_TextEngine* TTF_engine   = nullptr;
	TTF_Font*       StandardFont = nullptr;

	std::int32_t SCREEN_WIDTH;
	std::int32_t SCREEN_HEIGHT;
	std::vector<std::unique_ptr<Button>> UIButtons;
	
	struct MiniMap{
		bool visibility = true;
		float offset_X;
		float offset_Y;
		float size = 0.08f;
		SDL_FRect    bounds;
		
		SDL_AnimatedSprite marker;
		SDL_Sprite frame;
		SDL_Sprite map;
		
		MiniMap(SDL_Renderer* renderer, int32_t SCREEN_HEIGHT): 
			marker(renderer, GUI_Config::playerMarkerPath, {9.0f, 0.0f}, 1.0f),
			frame(renderer,  GUI_Config::minimapFramePath),
			bounds({10.0f, 10.0f, 150.0f, 120.0f}) 
		{
			this->offset_X = this->bounds.x;
			this->offset_Y = (SCREEN_HEIGHT - this->bounds.h - this->bounds.y);
			this->bounds.y = this->offset_Y;	
			
			this->marker.setAnimationState(true);		
		}
		~MiniMap(){

		}
	} minimap;

public:
	GraphicUserInterface(SDL_Renderer* renderer, TTF_TextEngine* TTF_engine, std::int32_t screen_width, std::int32_t screen_height);
	~GraphicUserInterface();

	UIAction HandleEvent(float X, float Y, bool hover, bool buttonDown, bool buttonUp);

	bool createButton(SDL_FRect bounds, const char* Texture, const char* t, UIAction action);
	bool removeButton(std::size_t index);
	void renderInterface();
	void updateScreenBounds(int32_t width, int32_t height);

	void setupMiniMap(SDL_Texture* mapTexture);
	void renderMiniMap(float playerX, float playerY, const Camera &camera);
	void switchMinimapState();
	void setMinimapState(bool state);
	
	void setupDebugMenu();
	void renderDebugMenu();

};

#endif /* GRAPHICUSERINTERFACE_H_ */
