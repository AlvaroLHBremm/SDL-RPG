#include "GameEngine.h"
static const char *TAG = "GAME_ENGINE";

/*     Declares and loads game parameters*/
GameEngine::GameEngine(void):
	gameEvents(),
	mouse()
{
	//SDL initialization
	this->SDL_FPS   = EngineConfig::TargetFPS; // Currently not used.
	this->targetFrameDurationNS = 1'000'000'000ULL / EngineConfig::TargetFPS;

	if (!SDL_Init(SDL_INIT_VIDEO)) { LOGE(TAG, "SDL_Init failed: %s", SDL_GetError()); exit(1); }
	if (!TTF_Init())               { LOGE(TAG,"TTF_Init failed: %s",  SDL_GetError()); exit(1); }

    if (!SDL_CreateWindowAndRenderer(
		EngineConfig::SDL_WINDOW_TITLE,
		EngineConfig::SDL_WINDOW_WIDTH,
		EngineConfig::SDL_WINDOW_HEIGHT,
		0,
		&SDL_window,
		&SDL_renderer))     	   { LOGE(TAG, "Window failed: %s", SDL_GetError()); exit(1);	}

    this->TTF_engine   = TTF_CreateRendererTextEngine(this->SDL_renderer);
	if (!this->TTF_engine)         { LOGE(TAG, "TTF    Failed: %s", SDL_GetError()); exit(1); }
	
	SDL_GetWindowSize(this->SDL_window, &this->SCREEN_WIDTH, &this->SCREEN_HEIGHT);

	this->Player = std::make_unique<Character>(
		"Test Player", 
		this->SDL_renderer,
		IMG_LoadTexture(this->SDL_renderer, "assets/character_sheet.png")
	); 
	
	// Initialize Graphic User Interface
	this->GUI = std::make_unique<GraphicUserInterface>(
		this->SDL_renderer,
		this->TTF_engine,
		this->SCREEN_WIDTH,
		this->SCREEN_HEIGHT
	);

	// Load custom cursor
	SDL_Surface *cursorSurface = IMG_Load("assets/cursors/cursor.png");
	if (!cursorSurface) { LOGE(TAG, "Failed to load cursor image: %s", SDL_GetError());}

	if(cursorSurface){
		this->mouse.cursor  = SDL_CreateColorCursor(cursorSurface, 0, 0);
		if(!this->mouse.cursor) {LOGE(TAG, "Failed to create cursor: %s", SDL_GetError());}
		if(this->mouse.cursor ) {SDL_SetCursor(this->mouse.cursor);}
		SDL_DestroySurface(cursorSurface);		
	}
	
	
	if(!this->map.SDL_load(this->SDL_renderer)){
		LOGE(TAG, "Unable setup map parameters");
	}

	// Register the custom color logger
	SDL_SetLogOutputFunction(CustomLogOutput, NULL);
	SDL_SetLogPriorities(SDL_LOG_PRIORITY_VERBOSE);

	this->setupDebugMenu();
} 


GameEngine::~GameEngine(void)
{
	 GUI.reset();
	 Player.reset();
	 this->map.releaseGraphics();
	 this->mouse.destroyCursor();
	 
	// Destroy SDL3 components
	TTF_DestroyRendererTextEngine (this->TTF_engine  );
	SDL_DestroyRenderer           (this->SDL_renderer); // Rendered shall be destroyed before the SDL window object
	SDL_DestroyWindow             (this->SDL_window  );

	TTF_Quit();
	SDL_Quit();
}

void GameEngine::updateGame(float deltaSeconds){
		
	this->KeyboardInputHandler(deltaSeconds);
	
	// Future updates:
    // Player animations
    // Character movement
    // Collision
    // Other game logic
}

bool GameEngine::loadGameAssets(const std::string& path)
{
	// 1. Load .map file
	if (!this->map.loadFromFile(path)) {
		LOGE(TAG, "Failed to load map.");
	    return false;
	}

	// 2. Setup camera based on map size on screen
	this->camera.setupCamera(this->map.width(), this->map.height(), SCREEN_WIDTH, SCREEN_HEIGHT);

	// 3. Turn all the tiles into a single texture
	if(!this->map.mapToTexture(this->camera)){
		LOGI(TAG, "GameEngine: Failed to create texture");
		return false;
	}
	
	// 4. Load all randomly generated assets.
	this->map.loadMapAssets();

	// 5. Generate combined map texture for GUI
	SDL_Texture* fullMapTexture = this->map.GetFullMapTexture(camera);
		if(!fullMapTexture){
		LOGE(TAG, "Failed to generate minimap texture.");
	}

	// 6. Initialize minimap
	this->GUI->setupMiniMap(fullMapTexture);
	
	// 7. Set initial player coordinates within map bounds
	this->Player->setCoordinates(this->map.width()*0.5, this->map.height()*0.5);
	
	return true;
}

float GameEngine::calculateDeltaTime(Uint64 &previousTime){
	Uint64 currentTime = SDL_GetTicksNS();
	Uint64 elapsedNS   = currentTime - previousTime;
	
	if((elapsedNS  < this->targetFrameDurationNS) && !this->gameEvents.unlimitedFPS){ 
		SDL_DelayPrecise(this->targetFrameDurationNS - elapsedNS);
		
		// Capture actual elapsed time after waiting.
        currentTime = SDL_GetTicksNS();
        elapsedNS = currentTime - previousTime;
	}
	
	// Update the reference timestamp.
    previousTime = currentTime;
	
	return SDL::nsToSeconds(elapsedNS);
}

int GameEngine::GameLoop(void)
{	
	if(!this->loadGameAssets(EngineConfig::placeholderMap)) return 0;
	
	Uint64 previousTime = SDL_GetTicksNS();
	
	while(this->gameEvents.running)
	{	
		// 1. Calculate current frame time
		float deltaTime = this->calculateDeltaTime(previousTime);
		this->SDL_FPS = SDL::getFPS(deltaTime); 
		
		// 2. Handle event and inputs           
		this->SDL_EventHandler(deltaTime);
		if (!this->gameEvents.running) break;

		// 3. Update simulation          
		this->updateGame(deltaTime);
		
		// 4. Call objects especialized render methods                   
		this->renderGame(deltaTime);

	}
	return 0;
}



int GameEngine::renderGame(float deltaTime)
{
	// 1. Clean window
	SDL_RenderClear(this->SDL_renderer);
	SDL_SetRenderDrawColor(this->SDL_renderer, 0, 0, 0, 255);
	const SDL_FRect clear = {0.0f, 0.0f, (float)this->SCREEN_WIDTH, (float)this->SCREEN_HEIGHT};
	SDL_RenderFillRect(this->SDL_renderer, &clear);

	// 2. Load map
	this->map.renderMap(this->camera, this->mouse.pos);

	// 3. Render asset ontop of map but under player
	this->map.renderAssets(this->camera, this->Player->tile.x, this->Player->tile.y, true, deltaTime);

	// 4. Render player sprite texture
	this->Player->renderCharacter(this->SDL_renderer, this->camera);

	// 5. Render assets in front of the player
	this->map.renderAssets(this->camera, this->Player->tile.x, this->Player->tile.y, false, deltaTime);

	// 6. render the minimap
	this->GUI->renderMiniMap(this->Player->tile.x, this->Player->tile.y, this->camera);
	
	// 7. render Graphical user interface
	this->GUI->renderInterface();

	// 8. Render debug menu
	//this->renderDebugMenu();
	
	// 9. Render everything onto the screen
	SDL_RenderPresent(this->SDL_renderer);
	
	
	return 0;
}

int GameEngine::KeyboardInputHandler(float deltaTime){
	const bool *key_states = SDL_GetKeyboardState(NULL);

	if(key_states[SDL_SCANCODE_ESCAPE]){	
		this->gameEvents.running = false;
		return 0;
	}
	
	this->Player->moveCharacter(key_states, deltaTime);


	if(key_states[SDL_SCANCODE_BACKSPACE]){
		this->camera.setupCamera(
			this->map.width(), 
			this->map.height(),
			SCREEN_WIDTH,
			SCREEN_HEIGHT
		);
	}

	return 0;
}

int GameEngine::SDL_EventHandler(float deltaTime)
{
	SDL_Event SDL_event;
	while (SDL_PollEvent(&SDL_event))
	{
		if (SDL_event.type == SDL_EVENT_QUIT) {	this->gameEvents.running = false;}
		
		Uint64 currentTime;
		switch (SDL_event.type) {
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
				if (SDL_event.button.button != SDL_BUTTON_LEFT) break; // Left mouse button clicked
				
				this->mouse.holding = true;
				this->mouse.lastClick = SDL_GetTicksNS();
				this->mouse.last.x = SDL_event.button.x;
				this->mouse.last.y = SDL_event.button.y;
				break;
			case SDL_EVENT_MOUSE_MOTION:
				if(this->mouse.holding){
					currentTime = SDL_GetTicksNS();
					if((currentTime - this->mouse.lastClick) > EngineConfig::delay){ // Move camera.
						this->camera.move(SDL_event.motion.xrel, SDL_event.motion.yrel);			
					}
				} else {
					this->camera.ScreenToTile(
						SDL_event.motion.x, 
						SDL_event.motion.y, 
						this->mouse.pos.x, 
						this->mouse.pos.y
					);
				}
				break;
			case SDL_EVENT_MOUSE_BUTTON_UP:
				if (SDL_event.button.button != SDL_BUTTON_LEFT) break;
				
				this->mouse.holding = false;
				currentTime = SDL_GetTicksNS();
				
				if((currentTime - this->mouse.lastClick) <= EngineConfig::delay){
					// Temporary managament of button functionality
					bool buttonUp = true;
					UIAction action = this->GUI->HandleEvent(SDL_event.button.x, SDL_event.button.y, false, false, buttonUp);
					
					if(action != UIAction::None) this->GraphicInterfaceHandler(action, SDL_event);	
					
					this->camera.ScreenToTile(
						SDL_event.motion.x, 
						SDL_event.motion.y, 
						this->mouse.pos.x, 
						this->mouse.pos.y
					);
	
				}
				break;
		}
		if (SDL_event.type == SDL_EVENT_MOUSE_WHEEL) {
			float wheelY = SDL_event.wheel.y;

			if (SDL_event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) wheelY = -wheelY;

			this->camera.scroll(wheelY, deltaTime);
			
			this->camera.ScreenToTile(
				SDL_event.motion.x, 
				SDL_event.motion.y, 
				this->mouse.pos.x, 
				this->mouse.pos.y
			);
		}
	}
	return 0;
}


void GameEngine::GraphicInterfaceHandler(UIAction action, SDL_Event &SDL_event){
	switch(action){
	case UIAction::Reset:
		this->camera.setupCamera(
			this->map.width(), 
			this->map.height(),
			SCREEN_WIDTH,
			SCREEN_HEIGHT
		);
		break;
	case UIAction::Quit:
		this->gameEvents.running = false;
		break;
	case UIAction::Debug:
		this->map.switchDebugState();
		break;
	case UIAction::switchMinimap:
		this->GUI->switchMinimapState();
		break;
	case UIAction::None:
		break;
	}
}



void GameEngine::setupDebugMenu(){
	this->textSheet = IMG_LoadTexture(this->SDL_renderer, "assets/characters.png");
	if(!this->textSheet) {LOGI(TAG, "No character sheet texture");}
}
void GameEngine::renderDebugMenu(){
	if(!this->textSheet) {
		LOGI(TAG, "No character sheet texture");
		return;
	}
	SDL_FPoint position = {30.0f, 30.0f};
	const float offset   = 10.0f;
	const float bounds   = 8.0f;
	const float size     = 3;
	const float padding  = 0;
	
	char buffer[10] = {" "};
	char index;
	
	SDL_FPoint cursor = {0.0f, 0.0f};
	const char* debugText = "printing test";
	for(int i = 0; debugText[i] != '\0'; i++){
		if(debugText[i] == '\n'){
			position.y += position.y*bounds*size;
			continue;
		}
		char c = 'g';
		const int glyphIndex = charSheetTable[static_cast<unsigned char>(c)];
		if (glyphIndex < 0) {
			// Advance cursor for space or skip unsupported character
			continue;
		}
		
		cursor.x = position.x + offset + i*bounds*size;
		cursor.y = position.y + offset;
		
		SDL_FRect source = {
			static_cast<float>(glyphIndex & 8), //(charSheetMap[debugText[i]] % 8)*bounds, //bounds*i + index,
			0,
			bounds,
			bounds
		};
		SDL_FRect destination = {
			cursor.x,
			cursor.y,
			std::round(bounds*size),
			std::round(bounds*size)
		};
		SDL_RenderTexture(this->SDL_renderer, this->textSheet, &source, &destination);		
	}
}







