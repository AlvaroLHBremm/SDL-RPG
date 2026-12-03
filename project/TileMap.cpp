#include "TileMap.h"
#include <fstream>
static const char *TAG = "TILEMAP";


TileMap::TileMap(){}
TileMap::~TileMap(){
	if(!this->tileset   ) SDL_DestroyTexture(this->tileset   );
	if(!this->mapTexture) SDL_DestroyTexture(this->mapTexture);
}

bool TileMap::SDL_load(SDL_Renderer *renderer){
	this->SDL_renderer = renderer;
	if(!SDL_renderer){
		LOGE(TAG, "Unable toa acess SDL renderer");
		return false;
	}
	
	this->tileset  = IMG_LoadTexture(this->SDL_renderer, "assets/tiles_sheet.png");
	if(!this->tileset) {
		LOGE(TAG, "Unable to open map tileset");
		return false;
	}
	
	this->tileSelect.setTexture(this->SDL_renderer, TileSet::tileSelectPath);
	
	// Force the tileset texture to use nearest-neighbor scaling right after loading it.
	SDL_SetTextureScaleMode(this->tileset, SDL_SCALEMODE_NEAREST);
	
	return true;
}


int TileMap::width()  const { return width_; }
int TileMap::height() const { return height_;}
int TileMap::depth()  const { return depth_; }

 void TileMap::getMapSize(int &X, int &Y, int &Z) const {
	X = this->width_;
	Y = this->height_;
	Z = this->depth_;
 }


Tile* TileMap::at(int x, int y, int z) {
    if (x < 0 || x >= width_  ||
        y < 0 || y >= height_ ||
        z < 0 || z >= depth_)
        return nullptr;

	std::size_t index =
        static_cast<std::size_t>(x)
        + static_cast<std::size_t>(width_) *
          (static_cast<std::size_t>(y)
         + static_cast<std::size_t>(height_) * z);
         
     // Safety check: ensure index never exceeds actual vector bounds
    if (index >= _Tiles.size()) {
        return nullptr; 
    }

    return &_Tiles[index];		
}

const Tile* TileMap::at(int x, int y, int z) const {
    if (x < 0 || x >= width_  ||
        y < 0 || y >= height_ ||
        z < 0 || z >= depth_)
        return nullptr;

    std::size_t index =
        static_cast<std::size_t>(x)
        + static_cast<std::size_t>(width_) *
          (static_cast<std::size_t>(y)
         + static_cast<std::size_t>(height_) * z);
         
     // Safety check: ensure index never exceeds actual vector bounds
    if (index >= _Tiles.size()) {
        return nullptr; 
    }

    return &_Tiles[index];
}

bool TileMap::saveToFile(const std::string& path) const {
    std::ofstream file(path);

    if (!file) return false;

    file << "test_01\n";
    file << this->width_  << ' ' 
         << this->height_ << ' ' 
         << this->depth_  << '\n';

	for (int z = 0; z < this->depth_; ++z) {
	    for (int y = 0; y < this->height_; ++y) {
	        for (int x = 0; x < this->width_; ++x) {
	            const Tile* tile = this->at(x, y, z);
	
	            file << static_cast<int>(tile->type) << ' '
	                 << static_cast<int>(tile->flags) << ' '
	                 << static_cast<int>(tile->elevation)
	                 << " ";
	        }
	        file << '\n';
	    }
	}

    return static_cast<bool>(file);
}


bool TileMap::loadFromFile(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
		LOGE(TAG, "No map named '%s'", path.c_str());
		return false;
	}
    

    std::string signature;
    if (!(file >> signature)) // Removed: || signature != "map_01"
        return false;
	
	this->mapName = signature;
	
    int newWidth, newHeight, newDepth;

    if (!(file >> newWidth >> newHeight >> newDepth))
        return false;
        

    if (newWidth <= 1 || newHeight <= 1 || newDepth <= 0 ||
        newWidth > MAX_WIDTH || newHeight > MAX_HEIGHT   || newDepth  > MAX_DEPTH)
        return false;
	
    std::vector<Tile> loaded(static_cast<std::size_t>(newWidth) * newHeight * newDepth);

    for (Tile& tile : loaded) {
        int type, flags, elevation;

        if (!(file >> type >> flags >> elevation)){
            return false;
		}

        if (type  < 0 || type  > 255 ||
            flags < 0 || flags > 255 ||
            elevation < 0 || elevation > 127){			
            return false;
		}

        tile.type      = static_cast<std::uint8_t>(type);
        tile.flags     = static_cast<std::uint8_t>(flags);
        tile.elevation = static_cast<std::int8_t>(elevation);
    }
    
    // Commit only after successfully loading all tiles.
    width_  = newWidth;
    height_ = newHeight;
    depth_  = newDepth;
    _Tiles  = std::move(loaded);
    
    //this->rgb.light = 0.5f;
    this->rgb.light = 1.0f;

    return true;
}


 void TileMap::renderMap(const Camera &camera, SDL_FPoint mouse) 
 {
	constexpr float tile_size = GameConfig::TILE_SIZE;
	
	// 1.. Try plotting map texture as a whole
	if(!this->mapTexture) {
		LOGE(TAG, "Map texture not loaded");
		return;
	}
	
	// 2. Set texture tint to red (R: 255, G: 0, B: 0) using integer values (0-255)
	SDL_SetTextureColorMod(
		this->mapTexture, 
		this->rgb.R*this->rgb.light,
		this->rgb.G*this->rgb.light,
		this->rgb.B*this->rgb.light
	);

	// 3. aaa
	SDL_FRect mapDestiny;
	SDL_GetTextureSize(this->mapTexture, &mapDestiny.w, &mapDestiny.h);
	mapDestiny = {
		camera.zoom*camera.x, 
		camera.zoom*camera.y, 
		camera.zoom*mapDestiny.w, 
		camera.zoom*mapDestiny.h
		};
	
	// 4. Temporary: color the texture background.
   	SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 0, 255);
	SDL_RenderFillRect(this->SDL_renderer, &mapDestiny);
	
	SDL_RenderTexture(this->SDL_renderer, this->mapTexture, nullptr, &mapDestiny);

	// 5. Mouse hover tile icon
	SDL_FRect destiny = camera.TileToScreen(mouse.x, mouse.y, 0.0f);
	this->tileSelect.render(this->SDL_renderer, destiny);
 }
 
 
 bool TileMap::mapToTexture(const Camera &camera)
 {
    LOGI(TAG, "X(%d) Y(%d) Z(%d)", this->width_, this->height_, this->depth_);
    constexpr float tile_size = GameConfig::TILE_SIZE;
    
	int fullWidth  = tile_size + ((this->width_ - 1) + (this->height_ - 1))*tile_size*0.5f;
    int fullHeight = tile_size + ((this->width_ - 1) + (this->height_ - 1))*tile_size*0.25f + (this->depth_ - 1)*tile_size*0.5f;
    LOGI(TAG, "%dx%d px", fullWidth, fullHeight);
    
    // 1. Create a map texture as a target render for all tiles. 
    SDL_Texture* newTexture = SDL_CreateTexture(
        this->SDL_renderer, 
        SDL_PIXELFORMAT_RGBA8888, 
        SDL_TEXTUREACCESS_TARGET, 
        fullWidth, 
        fullHeight
    );
    
    if (!newTexture) {
        LOGE(TAG, "Failed to create baked map texture: %s", SDL_GetError());
        return false;
    }
    
    // 2. Set the renderer target to our new texture
    if (!SDL_SetRenderTarget(this->SDL_renderer, newTexture)) {
        LOGE(TAG,"Failed to set render target: %s", SDL_GetError());
        SDL_DestroyTexture(newTexture);
        return false;
    }
    
    // 3. Clear the target texture (transparent background)
    SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 0, 0);
    SDL_RenderClear(this->SDL_renderer);
    
	for(int depth = this->depth_; depth >= 0; depth--){
		for(int row = 0; row < this->height_; row++){
			for(int col = 0; col < this->width_; col++){
			    const Tile* tile = this->at(col, row, depth);
	
		        if (!tile || tile->type == 0 ) continue;
		        
		      	const float textureWidthOffset = - tile_size*0.5f + fullWidth*0.5f;
		        const float elevation = depth*tile_size*0.5f;
		        	        
		        SDL_FRect source = {static_cast<float>(tile->type)*tile_size, 0, tile_size, tile_size};
		        SDL_FRect destiny = camera.TileToScreen(col, row, depth);
		        destiny.x += textureWidthOffset;
		        
				destiny = {
					col*tile_size*0.50f - row*tile_size*0.50f + textureWidthOffset,
					col*tile_size*0.25f + row*tile_size*0.25  + elevation,
					tile_size,
					tile_size
				};
				SDL_RenderTexture(this->SDL_renderer, this->tileset, &source, &destiny);
			}
		} 
	}
	// 5. Restore the render target back to the main window
	if(this->mapTexture) SDL_DestroyTexture(this->mapTexture);
	this->mapTexture = newTexture;
    SDL_SetRenderTarget(this->SDL_renderer, nullptr);
        
    return true;
 }
 
 
// TO DO: increase texture height to acomodate assets the the top border.
 SDL_Texture* TileMap::GetFullMapTexture(const Camera &camera) {
	if(!this->mapTexture) return nullptr;
	
	// 1. Get map texture size
	float textureWidth, textureHeight;
	SDL_GetTextureSize(this->mapTexture, &textureWidth, &textureHeight);
	
	// 2. Creat new independent  texture
	SDL_Texture* newTexture = SDL_CreateTexture(
        this->SDL_renderer, 
        SDL_PIXELFORMAT_RGBA8888, 
        SDL_TEXTUREACCESS_TARGET, 
        static_cast<int>(textureWidth), 
        static_cast<int>(textureHeight)
    );
    
    if(!newTexture){
		LOGE(TAG, "Failed to create new map texture");
		return nullptr;
	}
 
	// 3. Saves the current render target
    SDL_Texture* previousTarget = SDL_GetRenderTarget(this->SDL_renderer);

	// 4. Set render target to the new texture 
    SDL_SetRenderTarget(this->SDL_renderer, newTexture);
	
	// 5. Clean the new texture and copy the original
    SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 0, 0);
    SDL_RenderClear(this->SDL_renderer);
    SDL_RenderTexture(this->SDL_renderer, this->mapTexture, NULL, NULL);
	
	// 6. Render assets on texture	
	 for(size_t i : this->assetRenderOrder_)
	 { 
		const auto& asset     = assets_[i];
		
		SDL_FRect source =  {
			asset.source.x*TileSet::assetWidth,
			asset.source.y*TileSet::assetHeight,
			TileSet::assetWidth,
			TileSet::assetHeight
		};		
		SDL_FRect destiny = camera.TileToScreen(
			asset.bounds.x,
			asset.bounds.y,
			1.0f,
			asset.bounds.w,
			asset.bounds.h
		);		
		destiny.x -= camera.x;
		destiny.y -= camera.y;

		SDL_RenderTexture(this->SDL_renderer, this->assetTexture, &source, &destiny);
	 }
	
	// 7. Resets last render target
    SDL_SetRenderTarget(this->SDL_renderer, previousTarget);
	
	return newTexture; 
 }
 
 
 void TileMap::loadMapAssets(){
	// 1. Load amount of assets. ?Put this information on .map file later?
	int amount = static_cast<int>(this->height_*this->width_*0.2f);
	if(amount <= 0) return;
	
	// 2. Load asset texture.
	this->assetTexture = IMG_LoadTexture(this->SDL_renderer, "assets/trees/Tree_spritesheet.png");
	if(!this->assetTexture){
		LOGE(TAG, "Unable to load assets texture.");
		return;
	}
	
	// 3. Create randomized asset.
	for(int i = 0; i < amount; i++){
		std::random_device rd;
		std::uniform_int_distribution<int> sourceX(0,2);
		std::uniform_int_distribution<int> sourceY(0,10);
		std::uniform_int_distribution<int> X(0, this->width_-1);
		std::uniform_int_distribution<int> Y(0, this->height_-1);
		
		float SOURCE_Y;
		if(sourceY(rd) < 2) {SOURCE_Y = 0;}
		else                {SOURCE_Y = 1;}
		
		SDL_FPoint source = {static_cast<float>(sourceX(rd)), SOURCE_Y};
		SDL_FRect bounds  = {static_cast<float>(X(rd)), static_cast<float>(Y(rd)), 128.0f, 192.0f};
		this->assets_.emplace_back(source, bounds);
	}
	LOGI(TAG, "Asset size: %d", this->assets_.size());
	
	// 4. Ordain assets by tile position
	this->assetRenderOrder_.resize(assets_.size());
	
	std::iota(
	    assetRenderOrder_.begin(),
	    assetRenderOrder_.end(),
	    0
	);
	
	std::stable_sort(
	    assetRenderOrder_.begin(),
	    assetRenderOrder_.end(),
	    [this](size_t a, size_t b) {
	
	        const auto& A = assets_[a].bounds;
	        const auto& B = assets_[b].bounds;
	
	        return (A.x + A.y) < (B.x + B.y);
	    }
	);
}
 
 // Maybe use "const Character &player" instead of playerX and playerY.
 void TileMap::renderAssets(const Camera &camera, float playerX, float playerY, bool backgroundLayer, float DT){
	 // 1. Get player position to check for an asset texture collision check. Round it down because player can have midpoints.
	 playerX = std::floor(playerX);
	 playerY = std::floor(playerY);
	 const SDL_FRect player = camera.TileToScreen(playerX, playerY, 1.0f);
	 float zoom = camera.getZoom();
	 
	 // 1.1. Render player hitbox
	 SDL_FRect playerHitbox = player;
	 playerHitbox.x += 15.0f*zoom;
	 playerHitbox.w -= 30.0f*zoom;
	 playerHitbox.h -= 10.0f*zoom;
	 		 
	 SDL_SetTextureColorMod(
		this->assetTexture,
		this->rgb.R*this->rgb.light,
		this->rgb.G*this->rgb.light,
		this->rgb.B*this->rgb.light
	 );
	 
	 for(size_t i : this->assetRenderOrder_)
	 { 
		auto& asset = assets_[i];
		const float assetGridDepth  = asset.bounds.x + asset.bounds.y;
		const float playerGridDepth = playerX + playerY; 
		
		const bool playerOnGrass =
	        playerX == asset.bounds.x &&
	        playerY == asset.bounds.y &&
	        asset.source.y == 1;
		
		// 2. Render asset behind the player
		if(backgroundLayer){
			if(assetGridDepth > playerGridDepth) continue;
		} else{
			if(assetGridDepth <= playerGridDepth && !playerOnGrass) continue;
		}
	
		
		SDL_FRect source =  {
			asset.source.x*TileSet::assetWidth,
			asset.source.y*TileSet::assetHeight,
			TileSet::assetWidth,
			TileSet::assetHeight
		};
		
		// 3. Foreground grass overlay
	    if(playerOnGrass && !backgroundLayer){
	        source.x = 0.0f;
	        source.y = 2.0f * TileSet::assetHeight;
	    }
		
		SDL_FRect destiny = camera.TileToScreen(
			asset.bounds.x,
			asset.bounds.y,
			1.0f,
			asset.bounds.w,
			asset.bounds.h
		);
	
		// 4. Asset hitbox;
		SDL_FRect hitbox;
		if(asset.source.y == 0){ // 0 -> tree row. make tree transparent when behind it.
			hitbox = camera.TileToScreen(
				assets_.at(i).bounds.x, 
				assets_.at(i).bounds.y, 
				1.0f, 
				TileSet::assetWidth, 
				TileSet::assetHeight
			);
			
			// 4.1. Reduced asset hitbox. Character can be behind some adjacent foliage and only becomes transparent when character is mostly obscured.
			hitbox.x += 50.0f*zoom; hitbox.w -= 100.0f*zoom;
			hitbox.y += 64.0f*zoom; hitbox.h -= 128.0f*zoom;

			// 4.2. Hitbox collision check.
			const int speed  = 3; // hard coded velocity.To do: Speed * DT
			asset.opacity += SDL_HasRectIntersectionFloat(&playerHitbox, &hitbox) ? -speed : +speed;
			asset.opacity = std::clamp(asset.opacity, 128, 255);
		}
	
		SDL_SetTextureAlphaMod(this->assetTexture, asset.opacity);
		SDL_RenderTexture(this->SDL_renderer, this->assetTexture, &source, &destiny);
		
		// 5. Render debugging hitbox
		if(this->debug){ 
			if(asset.source.y == 0){
				SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 255, 255); // Red hitbox for trees
				SDL_RenderRect(this->SDL_renderer, &hitbox);
			}		
		}
	 }
	 if(this->debug){
		 SDL_SetRenderDrawColor(this->SDL_renderer, 255, 0, 0, 255); 
		 SDL_RenderRect(this->SDL_renderer, &playerHitbox);		
	 }
 }


 void TileMap::switchDebugState(){this->debug ^= true;}
 
 void TileMap::releaseGraphics()
{
    SDL_DestroyTexture(this->tileset);
    SDL_DestroyTexture(this->mapTexture);
    SDL_DestroyTexture(this->assetTexture);

    tileset      = nullptr;
    mapTexture   = nullptr;
    assetTexture = nullptr;
}
 
 
