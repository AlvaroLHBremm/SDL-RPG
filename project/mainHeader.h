#ifndef MAINHEADER_H_
#define MAINHEADER_H_

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>
#include <SDL3_image/SDL_image.h>

#include <cmath>
#include <cstdint> // uint8_t
#include <string>
#include <string_view>
#include <algorithm>

#include "tag_log.h"
#include "camera.h"
#include "SDL_sprite.h"


static const char *TAGG = "HEADER";

namespace GameConfig {
    inline constexpr float TILE_SIZE         = 64.0f;
}


#endif /* MAINHEADER_H_ */
