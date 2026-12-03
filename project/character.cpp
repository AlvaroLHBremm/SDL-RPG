#include "character.h"
static const char *TAG = "CHARACTER";

Character::Character(std::string name, SDL_Renderer* renderer, SDL_Texture* spriteTexture):
name(name), spriteTexture(spriteTexture)
{
	// 1. Create name text texture
	TTF_Font* textFont = TTF_OpenFont("assets/fonts/Roboto-Black.ttf", 12.0f);
	SDL_Color textColor = {255, 255, 255, 255};
	
	TTF_Font* outlineFont = TTF_OpenFont("assets/fonts/Roboto-Black.ttf", 12.0f);
	SDL_Color outlineColor = {0, 0, 0, 255};
	TTF_SetFontOutline(outlineFont, 2);
	
	// 2. Render both parts into separate surfaces
	SDL_Surface* outlineSurface = TTF_RenderText_Blended(outlineFont, this->name.c_str(), 0, outlineColor);
	SDL_Surface* textSurface    = TTF_RenderText_Blended(textFont,    this->name.c_str(), 0, textColor   );
	SDL_Surface* surface = nullptr;
	
	if (outlineSurface && textSurface) {
	    // 3. Position the inner text directly over the middle of the outline
	    SDL_Rect destRect = { 2, 2, textSurface->w, textSurface->h };
	    
	    // 4. Blit the inner text onto the outline surface
	    SDL_BlitSurface(textSurface, NULL, outlineSurface, &destRect);
	    surface = outlineSurface;
	}
	
	// 5. Cleanup the temporary inner text surface and fonts
	SDL_DestroySurface(textSurface);
	TTF_CloseFont(textFont);
	TTF_CloseFont(outlineFont);

	// 7. Create text texture from surface
	this->textSource = {static_cast<float>(surface->w), static_cast<float>(surface->h)};
	this->textTexture = SDL_CreateTextureFromSurface(renderer, surface);
	SDL_DestroySurface(surface);

	// 8. Setup other .sources and textures
	this->spriteSource = {0, 0, GameConfig::TILE_SIZE, GameConfig::TILE_SIZE*2.0f};
	this->ShadowTexture = IMG_LoadTexture(renderer, "assets/CharacterShadow.png");
}

Character::~Character(){
	if(!this->spriteTexture) SDL_DestroyTexture(this->spriteTexture);
	if(!this->textTexture)   SDL_DestroyTexture(this->textTexture);
	if(!this->ShadowTexture) SDL_DestroyTexture(this->ShadowTexture);
}

void Character::renderCharacter(SDL_Renderer *renderer, const Camera &camera)
{
	// 1. Render Character shadow
	SDL_FRect shadow = camera.TileToScreen(
		static_cast<int>(this->tile.x),
		static_cast<int>(this->tile.y),
		1.0f
	);
	SDL_RenderTexture(renderer, this->ShadowTexture, nullptr, &shadow);

	// 2. Render character. Update animation frame, if moving, 8/s.
	Uint64 currentTime = SDL_GetTicksNS();
	if(this->animation.state == true){
		if(currentTime - this->animation.frameUpdateTime > CharConfig::frameRate) {
			++this->animation.frame;
			this->animation.frameUpdateTime = currentTime;
		} 		
	} else{
		this->animation.frame = 0;
	}
	
	// Temporary free sprite used. Might change to 8 direction later
	this->spriteSource.x = (this->animation.frame     % CharConfig::spriteFrames   )*GameConfig::TILE_SIZE; 
	this->spriteSource.y = (this->animation.direction % CharConfig::spriteDirection)*GameConfig::TILE_SIZE*2.0f;
	
	SDL_FRect destination = camera.TileToScreen(
		static_cast<int>(this->tile.x),
		static_cast<int>(this->tile.y),
		1.0f,
		this->spriteSource.w,
		this->spriteSource.h
	);
	
	this->animation.state = false;
	SDL_RenderTexture(renderer, this->spriteTexture, &this->spriteSource, &destination);
		
	//	Render character name tag
	destination = {
		destination.x + GameConfig::TILE_SIZE*0.5f*camera.zoom - this->textTexture->w*0.5f,
		destination.y + GameConfig::TILE_SIZE*0.5f*camera.zoom,
		static_cast<float>(this->textTexture->w),
		static_cast<float>(this->textTexture->h)
	};
	SDL_RenderTexture(renderer,	this->textTexture, nullptr, &destination);
}

void Character::moveCharacter(const bool *key_states, float deltaTime){
	const float speed = 3.0f* deltaTime;
	
	// Player Control loop
	for (const auto& bind : bindings) {
		
		if (key_states[bind.scancode]) {
	        this->tile.x += bind.dx * speed;
	        this->tile.y += bind.dy * speed;
	        this->animation.direction = bind.direction;
	        this->animation.state     = true;
	    } 
	}
}


void Character::setCoordinates(float x, float y){
	if(x < 0 || y < 0) return;
	
	this->tile.x = std::floorf(x);
	this->tile.y = std::floorf(y);
}








