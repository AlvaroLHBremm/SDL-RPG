#include "GraphicUserInterface.h"
static const char *TAG = "GUI";
/*
	The most important concept to take away is that a pointer is not a container.
	Pointers represent addresses; vectors manage collections;
	smart pointers manage ownership. Once you separate those three responsibilities, dynamically
	creating and deleting game objects becomes much easier to reason about.
*/

GraphicUserInterface::GraphicUserInterface(SDL_Renderer* renderer, TTF_TextEngine* TTF_engine, std::int32_t screen_width, std::int32_t screen_height):
SCREEN_WIDTH  (screen_width),
SCREEN_HEIGHT (screen_height),
SDL_renderer  (renderer),
TTF_engine    (TTF_engine),
minimap(renderer, this->SCREEN_HEIGHT)
{
//	if (workingDir) { SDL_Log("Working directory: %s", SDL_GetCurrentDirectory()); SDL_free(workingDir);}	
	this->StandardFont = TTF_OpenFont("assets/fonts/Roboto-Black.ttf", 12.0f);
	if(!this->StandardFont) SDL_Log("TTF_OpenFont: %s", SDL_GetError());
	
	
	float heightOffset = this->SCREEN_HEIGHT - GUI_Config::buttonHeight- 10.0f;
	float widthOffset  = 200.0f;
	
	
	if(!this->createButton(
		{250.0f, heightOffset, GUI_Config::buttonWidth, GUI_Config::buttonHeight}, 
		GUI_Config::buttonTemplate, 
		"Reset", 
		UIAction::Reset)) {
		SDL_Log("Button 1 creation failed.");
	}
	if(!this->createButton(
		{360.0f, heightOffset, GUI_Config::buttonWidth, GUI_Config::buttonHeight}, 
		GUI_Config::buttonTemplate, 
		"Quit", 
		UIAction::Quit)) {
		SDL_Log("Button 2 creation failed.");
	}
	if(!this->createButton(
		{470.0f, heightOffset, GUI_Config::buttonWidth, GUI_Config::buttonHeight}, 
		GUI_Config::buttonTemplate, 
		"Debug", 
		UIAction::Debug)) {
		SDL_Log("Button 3 creation failed.");
	}
	if(!this->createButton(
		{580.0f, heightOffset, GUI_Config::buttonWidth, GUI_Config::buttonHeight}, 
		GUI_Config::buttonTemplate, 
		"Minimap", 
		UIAction::switchMinimap)) {
		SDL_Log("Button 4 creation failed.");
	}					
}

GraphicUserInterface::~GraphicUserInterface(void){
	TTF_CloseFont(this->StandardFont);
}


bool GraphicUserInterface::createButton(SDL_FRect bounds, const char* Texture, const char* text, UIAction action)
{
		if (!SDL_renderer || !StandardFont) {
			LOGE(TAG, "No renderer or font available");
			return false;
		}

		auto newButton = std::make_unique<Button>(bounds, text, action);

		SDL_Color color = {255, 255, 255, 255};
		SDL_Surface* surface = TTF_RenderText_Blended(
			this->StandardFont,
			newButton->text.c_str(),
			0,
			color
		);

		 if (!surface) {
			 LOGE(TAG, "Surface = nullptr");
			 return false;
		 }

		 // Obtain dimensions BEFORE destroying the surface.
		 float textW = static_cast<float>(surface->w);
		 float textH = static_cast<float>(surface->h);

		 newButton->textTexture = SDL_CreateTextureFromSurface(this->SDL_renderer, surface);
		 newButton->texture     = IMG_LoadTexture(this->SDL_renderer, Texture);

		 SDL_DestroySurface(surface);

		 if (!newButton->textTexture) { LOGE(TAG, "Text texture = nullptr"); return false; }

		 // Center text inside button.
		newButton->destiny = {
			bounds.x + (bounds.w - textW) / 2.0f,
			bounds.y + (bounds.h - textH) / 2.0f,
			textW,
			textH
		};

		this->UIButtons.push_back(std::move(newButton));

		return true;
}

bool GraphicUserInterface::removeButton(std::size_t index)
{
    if (index >= this->UIButtons.size()) return false;

    this->UIButtons.erase(this->UIButtons.begin() + index);

    return true;
}

UIAction GraphicUserInterface::HandleEvent(float X, float Y, bool hover, bool buttonDown, bool buttonUp)
{
    for (const auto& button : this->UIButtons) {
        if (!button->visible) continue;
		
		bool boundCheck = false;
		
		// Check all buttons for hitbox
        const SDL_FRect& rect = button->bounds;
        if (X >= rect.x && X < rect.x + rect.w &&
            Y >= rect.y && Y < rect.y + rect.h)
        {
			boundCheck = true;
        }
        
        if(!boundCheck && buttonDown) button->buttonDown = false;
        		
		button->buttonDown  = buttonDown && boundCheck;
		button->buttonHover = hover    && boundCheck;
		if(boundCheck && buttonUp) {
			LOGI(TAG, "Button clicked: %s", button->text.c_str());
			return button->action;
		}
    }
    // Check for minimap hitbox
    const SDL_FRect& rect = this->minimap.bounds;
    if (X >= rect.x && X < rect.x + rect.w &&
	    Y >= rect.y && Y < rect.y + rect.h)
		return UIAction::None;    

    return UIAction::None;
}

void GraphicUserInterface::renderInterface()
{
    for (const auto& button : this->UIButtons) {

        if(!button->visible) continue;
    
        if(button->texture){
			SDL_FRect source = {
				0.0f,
				button->buttonDown ? GUI_Config::buttonHeight : 0.0f,
				GUI_Config::buttonWidth,
				GUI_Config::buttonHeight
			};
	        SDL_RenderTexture(
				this->SDL_renderer,
				button->texture,
	            &source,
	            &button->bounds
	        );			
		} else{
			SDL_SetRenderDrawColor(this->SDL_renderer, 50, 50, 50, 255);
    		SDL_RenderFillRect(this->SDL_renderer, &button->bounds);
		}
        
        // Text texture
        SDL_RenderTexture(
			this->SDL_renderer,
			button->textTexture,
            nullptr,
            &button->destiny
        );
    }
}

// To do: Finding the source of the weird offset.
void GraphicUserInterface::renderMiniMap(float playerX, float playerY, const Camera &camera){
	if(this->minimap.visibility){
		// 1. Create exclusive render zone
		SDL_SetRenderTarget(this->SDL_renderer, NULL);
		SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 0, 255);	
		SDL_RenderFillRect(this->SDL_renderer, &this->minimap.bounds);
		SDL_Rect square = SDL::FRectToRect(this->minimap.bounds);		
		SDL_SetRenderClipRect(this->SDL_renderer, &square); // clip to minimap boundaries
		
		// 2. PLOTTING MINIMAP
		const float OffsetX = this->minimap.bounds.w*0.25f;//37.0f;
		const float OffsetY = this->minimap.bounds.h*0.30f;//37.0f;
		float bias = this->SCREEN_WIDTH / this->minimap.bounds.w;
		
		SDL_FRect mapDestiny = this->minimap.map.getBounds();
		const float zoom  = this->minimap.size * camera.zoom;
		mapDestiny = {
	        this->minimap.bounds.x + camera.x*zoom + OffsetX,
	        this->minimap.bounds.y + camera.y*zoom + OffsetY,
	        mapDestiny.w * zoom,
	        mapDestiny.h * zoom
	    };    
		this->minimap.map.render(this->SDL_renderer, mapDestiny);

		// 3. MINI MAP PLAYER MARKER
		SDL_FRect marker = this->minimap.marker.getBounds(); 
		SDL_FRect player = camera.TileToScreen(std::floor(playerX), std::floor(playerY), 1.0f, marker.w, marker.h);
		marker.x = std::round(this->minimap.bounds.x + zoom*player.x - marker.w*0.5f + OffsetX);
		marker.y = std::round(this->minimap.bounds.y + zoom*player.y - marker.h*0.75f + OffsetY);
		this->minimap.marker.render(this->SDL_renderer, marker);
		
		// 4. MINIMAP FRAME
		SDL_SetRenderClipRect(this->SDL_renderer, NULL); // resumes cliping
		SDL_FRect frame = this->minimap.frame.getBounds();
		frame.x = this->minimap.bounds.x - 1; 
		frame.y = this->minimap.bounds.y - 1;
		this->minimap.frame.render(this->SDL_renderer, frame);
	}
}

void GraphicUserInterface::setupMiniMap(SDL_Texture* mapTexture){
	this->minimap.map.setTexture(mapTexture);
}


void GraphicUserInterface::updateScreenBounds(int32_t width, int32_t height){
	this->SCREEN_WIDTH  = width;
	this->SCREEN_HEIGHT = height;
}

void GraphicUserInterface::switchMinimapState()        {this->minimap.visibility ^= true;}
void GraphicUserInterface::setMinimapState(bool state) {this->minimap.visibility = state;}

void GraphicUserInterface::setupDebugMenu(){
	// 1. Create name text texture
	TTF_Font* textFont = TTF_OpenFont("assets/fonts/Roboto-Black.ttf", 12.0f);
	SDL_Color textColor = {255, 255, 255, 255};

	// 2. Render parts into separate surfaces
	SDL_Surface* textSurface    = TTF_RenderText_Blended(textFont, "FPS: ", 0, textColor   );
	SDL_Surface* surface = nullptr;
	
	if (textSurface) {
	    // 3. Position the inner text directly over the middle of the outline
	    SDL_Rect destRect = { 0, 0, textSurface->w, textSurface->h };
	}
	
	// 5. Cleanup the temporary inner text surface and fonts
	SDL_DestroySurface(textSurface);
	TTF_CloseFont(textFont);

/*	// 7. Create text texture from surface
	this->textSource = {static_cast<float>(surface->w), static_cast<float>(surface->h)};
	this->textTexture = SDL_CreateTextureFromSurface(renderer, surface);
	SDL_DestroySurface(surface);

	// 8. Setup other .sources and textures
	this->spriteSource = {0, 0, GameConfig::TILE_SIZE, GameConfig::TILE_SIZE};
	this->ShadowTexture = IMG_LoadTexture(renderer, "assets/CharacterShadow.png");*/
}

void GraphicUserInterface:: renderDebugMenu(){
	
}








