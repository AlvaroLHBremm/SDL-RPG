#ifndef TILEMAP_H_
#define TILEMAP_H_

#define MAX_WIDTH  512
#define MAX_HEIGHT 512
#define MAX_DEPTH  128

#pragma once
#include "mainHeader.h"

#include <cstdint> // uint8_t
#include <algorithm> // std::stable_sort
#include <numeric>   // std::iota
#include <vector>
#include <cmath>
#include <random>
#include <memory> // unique_ptr
#include <utility>
#include <algorithm>    // std::sort, std::clamp
#include <SDL3_image/SDL_image.h> // texture

class Character;

namespace TileSet{
	 inline constexpr float assetWidth  = 128.0f;
	 inline constexpr float assetHeight = 192.0f;
	 inline constexpr const char* tileSelectPath = "assets/select.png";
	 inline constexpr const char* playerMarkerPath = "assets/PlayerMarker.png";
} 

namespace TileFlags {
    constexpr std::uint8_t Collision   = 1 << 0;
    constexpr std::uint8_t Interactive = 1 << 1;
    constexpr std::uint8_t Breakable   = 1 << 2;
}

struct Tile {
    std::uint8_t type = 0;
    std::uint8_t flags = 0;
    std::int8_t  elevation = 0; // Height size of the tile, not to be confused with its depth
    
    static constexpr uint8_t COLLISION = 1 << 0;
    static constexpr uint8_t INTERACTION = 1 << 1;

    bool hasCollision() const {
        return (flags & COLLISION) != 0;
    }
};

struct assets{ //10%
	SDL_FPoint source{}; // spurce.x*bounds.w ?
	SDL_FRect  bounds{};
	int opacity = 255;
	assets(SDL_FPoint source, SDL_FRect bounds) : source(source), bounds(bounds) {}
};


class TileMap {
private:
	std::string mapName = "---";
    int width_  = 0;
    int height_ = 0;
    int depth_  = 0;
    
	bool debug = false;

	struct RGB{
		float light    = 1.0f;
		std::uint8_t R = 255;
		std::uint8_t G = 255;
		std::uint8_t B = 255;
		std::uint8_t A = 255;
	} rgb;
    
    SDL_AnimatedSprite tileSelect = SDL_AnimatedSprite({8.0f,0.0f}, 1.0f);
    
    SDL_Texture  *tileset      = nullptr;
    SDL_Texture  *mapTexture   = nullptr;
    SDL_Texture  *assetTexture = nullptr;
    SDL_Renderer *SDL_renderer = nullptr;
    
    std::vector<Tile> _Tiles;
    std::vector<assets> assets_;
    std::vector<size_t> assetRenderOrder_;
    
    std::size_t index(int x, int y, int z) const {
	    return static_cast<std::size_t>(x)  +
	           static_cast<std::size_t>(width_) *
	           (static_cast<std::size_t>(y) + 
	           static_cast<std::size_t>(height_) * z);
    }

public:
	// - 1. Object intialization/destruction/loading
    TileMap();
    ~TileMap();
    void releaseGraphics();
    bool SDL_load(SDL_Renderer *renderer);
    
    // - 2. Set parameters
    void switchDebugState();
 
 	// - 3. Get map parameters
    int width()  const;
    int height() const;
    int depth()  const;
    void getMapSize(int &X, int &Y, int &Z) const;

	// - 4. Get individual tile information
    Tile* at(int x, int y, int z);
    const Tile* at(int x, int y, int z) const;

	// - 5. Map file management
    bool loadFromFile(const std::string& path);
    bool saveToFile(const std::string& path) const;
    
    // - 6. Map Rendering/texture management
    void renderMap(const Camera &camera, SDL_FPoint mouse);
    bool mapToTexture(const Camera &camera);
    bool mapAssetToTexture(const Camera &camera); // Not implemented
    SDL_Texture* GetFullMapTexture(const Camera &camera);
    
    // - 7. Asset handling
    void loadMapAssets();
    void renderAssets(const Camera &camera, float playerX, float playerY, bool backgroundLayer, float DT);
};





#endif /* TILEMAP_H_ */
