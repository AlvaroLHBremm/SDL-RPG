#ifndef CAMERA_H_
#define CAMERA_H_

namespace CameraConfig{
	inline constexpr float standardZoom = 1.0f;
	inline constexpr float maxZoom = 1.5f;
	inline constexpr float minZoom = 0.75f;
	inline constexpr float SCROLL_SPEED = 3.0f;
	inline constexpr float TILE_SIZE = 64.0f; //Solve this shit
}

class Camera
{
public:
	float zoom = 1.0f;
	float x = 0;
	float y = 0;
	float mapScreenOffset = 0;
	
	void setupCamera(int tileWidth, int tileHeight, float SDL_WINDOW_WIDTH, float SDL_WINDOW_HEIGHT){
		// Center map on screen
		this->x = SDL_WINDOW_WIDTH*0.5f - tileWidth*CameraConfig::TILE_SIZE*0.5f;
		this->y = (SDL_WINDOW_HEIGHT - tileHeight*(CameraConfig::TILE_SIZE*0.5))*0.5f;
		this->mapScreenOffset = -CameraConfig::TILE_SIZE*0.5f + tileWidth*CameraConfig::TILE_SIZE*0.5f;
		this->zoom = CameraConfig::standardZoom;
	}
	
	// All parameters in TileToScreen() are rounded to prevent the renderer from mixing adjacent tile pixels.
	SDL_FRect TileToScreen(float col, float row, float elevation, float tileWidth=CameraConfig::TILE_SIZE, float tileHeight=CameraConfig::TILE_SIZE) const {
		static constexpr float T = CameraConfig::TILE_SIZE;
		float heightOffset = 0;
		float widthOffset = 0;
		if(tileHeight != T){
			if(tileHeight > T) heightOffset = tileHeight - T;
			if(tileHeight < T) heightOffset = (T - tileHeight)/2.0f;			
		}
		if(tileWidth != T){
			if(tileWidth > T) widthOffset = (T - tileWidth)/2.0f;
			if(tileWidth < T) widthOffset =  (-1)*(tileWidth - T)/2.0f;		
		}
		return {
			std::round(this->zoom*(col*T*0.50f - row*T*0.50f + this->x + this->mapScreenOffset + widthOffset)),
			std::round(this->zoom*(col*T*0.25f + row*T*0.25f + this->y - elevation*T*0.50f - heightOffset)),
			std::round(this->zoom*tileWidth),
			std::round(this->zoom*tileHeight)
		};
	}
	
	bool ScreenToTile(float screenX, float screenY, float &col_T, float &row_T) const
	{
	    constexpr float T = CameraConfig::TILE_SIZE;
	    if (zoom <= 0.0f) return false;
	
	    // 1. Undo the camera transformation.
	    float localX = (screenX / zoom) - this->x - this->mapScreenOffset;
	    float localY = (screenY / zoom) - this->y;
	
	    // 2. Undo the isometric projection.
	    float col = (localX  + 2.0f * localY) / T;
	    float row = (-localX + 2.0f * localY) / T;
	
	    // 3. Identify the ground diamond containing
	    // the mouse point.
	    //
	    // Each tile's projection origin is its
	    // top vertex. The diamond occupies:
	    // x = [-T/2, T/2]
	    // y = [0, T/2]
	    //
	    // Shift localY to reference the tile center.
	    float centerY = localY - T * 0.25f;
	
	    float centerCol = (localX + 2.0f * centerY) / T;
	    float centerRow = (-localX + 2.0f * centerY) / T;
	
	    col_T = static_cast<int>(std::round(centerCol));
	    row_T = static_cast<int>(std::round(centerRow));
	
	    return true;
	}
	
	void move(float x, float y){
		this->x += x;
		this->y += y;
	}
	void scroll(float wheelScroll, float dt){
		this->zoom += wheelScroll * (CameraConfig::SCROLL_SPEED * dt);
		this->zoom = std::clamp(this->zoom, CameraConfig::minZoom, CameraConfig::maxZoom);
	}
	float getZoom() const {return this->zoom;}
	
};



#endif /* CAMERA_H_ */
