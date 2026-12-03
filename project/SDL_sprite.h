/*
 * SDL_sprite.h
 *
 *  Created on: 1 de dez. de 2026
 *      Author: albre
 */

#ifndef SDL_SPRITE_H_
#define SDL_SPRITE_H_

// Handle singular sprite texture
class SDL_Sprite{
protected:
	bool         visible = true; 
	SDL_FRect    bounds  = {0,0,0,0};
	SDL_Texture* texture = nullptr; 

public:
	SDL_Sprite(SDL_Renderer* renderer, const std::string& path) {this->setTexture(renderer, path);}
	SDL_Sprite(SDL_Texture* texture)                            {this->setTexture(texture);}
	SDL_Sprite() {};
	
	~SDL_Sprite(){if(this->texture) SDL_DestroyTexture(this->texture);}
	
	void setTexture(SDL_Renderer *renderer, const std::string& path){
		if(this->texture) SDL_DestroyTexture(this->texture);
		this->texture = IMG_LoadTexture(renderer, path.c_str());
		SDL_GetTextureSize(this->texture, &this->bounds.w, &this->bounds.h);
	}
	void setTexture(SDL_Texture* newTexture){
		if(!newTexture) return;
		if(this->texture)  SDL_DestroyTexture(this->texture);
		
		this->texture = newTexture;
		SDL_GetTextureSize(this->texture, &this->bounds.w, &this->bounds.h);
	}	
	void render(SDL_Renderer *renderer, SDL_FRect destination) const {
		if(this->visible && texture) {
			SDL_RenderTexture(renderer, this->texture, nullptr, &destination);
		}
	}
	SDL_FRect getBounds() const { return this->bounds;}

	SDL_Sprite(const SDL_Sprite&) = delete;
	SDL_Sprite& operator=(const SDL_Sprite&) = delete;
};

// Handle animated sprites
class SDL_AnimatedSprite: public SDL_Sprite {
private:
	bool animationState    = true;
	std::uint8_t frame     = 0; // Horizontal axis
	SDL_FPoint sheet       = {0, 0};
	SDL_FRect source       = {0, 0, 0, 0};
	Uint64 frameUpdateTime = 0;
	Uint64 time            = 0;
	float spriteWidth      = 0.0f;	
		
	Uint64 setAnimationSpeed(float speed){
		if (speed <= 0.0f || this->sheet.x <= 0.0f) return 0;
		return static_cast<Uint64>(1000.0f / std::roundf(speed * this->sheet.x) * 1'000'000LL);
	}
	void setup(){
		this->source.w = (this->bounds.w / this->sheet.x);
		this->source.h = this->bounds.h;
	}
	void updateFrame(){
		Uint64 currentTime = SDL_GetTicksNS();
		if(this->animationState && ((currentTime - this->time) > this->frameUpdateTime)){
			this->frame = (++this->frame % static_cast<int>(this->sheet.x-1.0f));
			this->time  = currentTime;	
		}
	}

public:
	
	SDL_AnimatedSprite(SDL_Renderer *renderer, const std::string& path,	SDL_FPoint sheetSize, float speed): 
		SDL_Sprite(renderer, path), sheet(sheetSize),	frameUpdateTime(this->setAnimationSpeed(speed)) {this->setup();}
		
	SDL_AnimatedSprite(SDL_Texture* texture, SDL_FPoint sheetSize, float speed):
		SDL_Sprite(texture), sheet(sheetSize),frameUpdateTime(this->setAnimationSpeed(speed))           {this->setup();}
		
	SDL_AnimatedSprite(SDL_FPoint sheetSize, float speed): 
		SDL_Sprite(), sheet(sheetSize), frameUpdateTime(this->setAnimationSpeed(speed))                 {this->setup();}
		
	
	void setAnimationState(bool state) {this->animationState = state;}
	void switchAnimationState()        {this->animationState ^= true;}
	SDL_FRect getBounds() const {
		return this->source;
	}
	void render(SDL_Renderer* renderer, SDL_FRect destination){
		// 1. Check the texture existance 
		if(!this->texture) return;
		
		// 2. Update animation frame
		this->updateFrame();
		this->setup();
		
		// 3. Select the correct frame sprite
		this->source.x = static_cast<float>(this->frame) * this->source.w;

		//4. Render sprite
		SDL_RenderTexture(renderer, this->texture, &this->source, &destination);
	}
};

		//LOGI(TAGG, "W:%0.1f H:%0.1f", this->spriteWidth, this->bounds.h);
		//LOGI(TAGG, "X:%0.1f Y:%0.1f W:%0.1f H:%0.1f", this->source.x,this->source.y,this->source.w,this->source.h);
		//LOGI(TAGG, "X:%0.1f Y:%0.1f W:%0.1f H:%0.1f", destination.x,destination.y,destination.w,destination.h);


class SDL{
public:
	static inline SDL_Rect FRectToRect(const SDL_FRect frect){
		return {
			static_cast<int>(std::roundf(frect.x)),
			static_cast<int>(std::roundf(frect.y)),
			static_cast<int>(std::roundf(frect.w)),
			static_cast<int>(std::roundf(frect.h))
		};		
	}
	static inline Uint64 secondsToNS(float time){
		return (1'000'000'000ULL * time);
	}
	static inline float nsToSeconds(Uint64 nanoseconds){
		constexpr float denominator = 1.0f / 1'000'000'000ULL;
		return (denominator * nanoseconds);
	}
	static inline float getFPS(float deltaTime){
		return  (1.0f / deltaTime);
	}
};



/*// Handle a sheet of multiple textures
class SDL_SpriteSheet: public SDL_Sprite {
protected:
	SDL_FRect source{0,0,0,0};
	SDL_FPoint sheet{0,0};
	
public:
	SDL_SpriteSheet(SDL_Renderer *renderer,	const std::string& path, SDL_FPoint sheetSize): 
		SDL_Sprite(renderer, path),	sheet(sheetSize){}
	SDL_SpriteSheet(SDL_Texture* texture, SDL_FPoint sheetSize): 
		SDL_Sprite(texture), sheet(sheetSize){}
	SDL_SpriteSheet(SDL_FPoint sheetSize): sheet(sheetSize){}
	
	SDL_FRect* getSource(float X, float Y){
		if(this->sheet.x - 1){
			int sourceX = static_cast<int>(X * this->bounds.w) & (static_cast<int>(this->bounds.x) - 1);
			this->source.x = static_cast<int>(sourceX);	
		}
		if(this->sheet.y - 1){
			int sourceY = static_cast<int>(Y * this->bounds.h) & (static_cast<int>(this->bounds.y) - 1);
			this->source.y = static_cast<int>(sourceY);			
		}
		return &this->source;
	}
	void render(SDL_Renderer *renderer, SDL_FRect destination){
		if(this->visible && texture) {
			SDL_RenderTexture(renderer, this->texture, &this->source, &destination);
		}
	}
	SDL_FRect getSource() {return this->source;}
};*/



#endif /* SDL_SPRITE_H_ */
