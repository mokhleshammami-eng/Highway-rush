#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

// Screen dimensions
#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 800
#define LANE_WIDTH (SCREEN_WIDTH / 5)
#define NUM_LANES 5

// 3D rotation frames
#define PLAYER_FRAMES 48

// Total number of unique NPC car textures
#define NUM_NPC_TYPES 19

// Number of available player cars
#define NUM_PLAYER_CARS 3  // Changed from 2 to 3

// Game states
typedef enum {
    STATE_SPLASH,           // NEW: Intro Screen
    STATE_MENU,
    STATE_CAR_SELECT,       // NEW: Car selection state
    STATE_START_ANIMATION,
    STATE_PLAYING,
    STATE_GAMEOVER
} GameState;

// Entity types
typedef enum {
    ENTITY_CAR_RED,
    ENTITY_CAR_POLICE,
    ENTITY_CAR_GREEN,
    ENTITY_CAR_YELLOW,
    ENTITY_CAR_PURPLE,
    ENTITY_CAR_TAXI,
    ENTITY_CAR_BLUE,
    ENTITY_CAR_BLACK,
    ENTITY_CAR_WHITE,
    ENTITY_CAR_TRUCK,
    ENTITY_CAR_SUV,
    ENTITY_CAR_COUPE,
    ENTITY_CAR_AMBULANCE,
    ENTITY_CAR_FIRETRUCK,
    ENTITY_CAR_BUS,
    ENTITY_CAR_PICKUP,
    ENTITY_CAR_VAN,
    ENTITY_CAR_LIMO,
    ENTITY_CAR_SPORT,
    ENTITY_BARRIER
} EntityType;

// Car colors for fallback textures
typedef enum {
    CAR_RED, CAR_POLICE, CAR_GREEN, CAR_YELLOW, CAR_PURPLE, CAR_ORANGE, CAR_BLUE, CAR_WHITE, CAR_BLACK
} CarColor;

// Player car types
typedef enum {
    PLAYER_CAR_RED,
    PLAYER_CAR_BLUE,
    PLAYER_CAR_BLACK_SPORT  // NEW: Black sport car
} PlayerCarType;

// Power types
typedef enum {
    POWER_NONE,
    POWER_DOUBLE_POINTS,   // Red car: 2x points
    POWER_SLOW_MO,         // Blue car: slow motion
    POWER_PHANTOM          // Black car: pass through cars
} PowerType;

// Road environment types
typedef enum {
    ROAD_NORMAL,
    ROAD_SNOWY,
    ROAD_DESERT
} RoadType;

// Entity structure
typedef struct {
    float x, y;
    float speed;
    int lane;
    EntityType type;
    bool active;
    int width, height;
    int originalWidth, originalHeight;
    bool chased;
} Entity;

// Particle for effects
typedef struct {
    float x, y;
    float vx, vy;
    float life;
    Uint8 r, g, b, a;
    float size;
} Particle;

// Player structure
// In the Player structure definition (around line 85-110), add:
typedef struct {
    float x, y;
    int lane;
    int width, height;
    float animationOffset;
    bool isAnimating;
    int originalWidth, originalHeight;
    PlayerCarType carType;  // NEW: Track which car player is using

    // NEW: Power system variables
    PowerType activePower;
    float powerTimer;          // Time left for active power
    float cooldownTimer;       // Time left until power can be used again
    bool powerReady;           // Power is ready to use
    bool powerActive;          // Power is currently active
    int phantomFlashCounter;   // For visual feedback during phantom mode

    // NEW: Turning state for hitbox adjustment
    bool isTurning;            // Whether car is currently turning
} Player;

// Game structure
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;

    // Storage for 3D rotation frames for different player cars
    SDL_Texture* playerRedFrames[PLAYER_FRAMES];
    SDL_Texture* playerBlueFrames[PLAYER_FRAMES];  // NEW: Blue car frames
    SDL_Texture* playerBlackSportFrames[PLAYER_FRAMES];  // NEW: Black sport car frames
    SDL_Texture* playerTexture;

    SDL_Texture* carTextures[NUM_NPC_TYPES];
    SDL_Texture* barrierTexture;
    TTF_Font* font;
    TTF_Font* titleFont;
    TTF_Font* scoreFont;
    TTF_Font* smallFont; // NEW: Smaller font for names

    // Audio
    Mix_Chunk* shiftSound;
    Mix_Chunk* crashSound;
    Mix_Chunk* engineSound;
    Mix_Music* menuMusic;
    Mix_Chunk* scoreSound;
    Mix_Chunk* barrierSound;

    // Particles
    Particle particles[100];
    int particleCount;

    GameState state;
    Player player;
    Entity entities[50];
    int numEntities;
    int score;
    int bestScore;
    float roadOffset;
    float menuFade;
    bool fading;
    float animationTimer;
    float engineVolume;
    int currentChannel;
    float timeScale;
    float shakeIntensity;
    float shakeTimer;

    // Police Chase Variables
    bool isChasing;
    float chaseTimer;

    // Start Animation Police Car
    Entity startPoliceCar;
    bool showStartPolice;

    // Splash Screen Variables
    float splashTimer;
    float splashAlpha;

    // === NEW: Speedometer Variable ===
    float displaySpeed;

    // Timer Variable
    float gameTimer;

    // Car selection variables
    int selectedCarIndex;
    float carSelectTimer;
    bool carSelectConfirmed;

    // Power system
    bool powerKeyPressed;      // Track if power key is pressed
    SDL_Texture* powerIconTexture;
    SDL_Texture* powerReadyTexture;
    SDL_Texture* powerActiveTexture;
    SDL_Texture* powerCooldownTexture;

    // NEW: Road environment system
    RoadType currentRoad;
    float roadChangeTimer;
    float roadTransitionTimer;
    bool roadTransitioning;
    SDL_Color normalRoadColor;
    SDL_Color normalLineColor;
    SDL_Color snowyRoadColor;
    SDL_Color snowyLineColor;
    SDL_Color desertRoadColor;
    SDL_Color desertLineColor;
    SDL_Color currentRoadColor;
    SDL_Color currentLineColor;
    SDL_Color targetRoadColor;
    SDL_Color targetLineColor;
} Game;

// Function prototypes
bool initSDL(Game* game);
void closeSDL(Game* game);
void handleEvents(Game* game, bool* running);
void updateGame(Game* game, float deltaTime);
void renderMenu(Game* game);
void renderCarSelect(Game* game);  // NEW: Car selection render function
void renderStartAnimation(Game* game);
void renderGame(Game* game);
void renderGameOver(Game* game);
void renderSplash(Game* game); // NEW
void spawnEntity(Game* game);
void updateEntities(Game* game, float deltaTime);
int getLaneX(int lane);
void renderText(Game* game, const char* text, int x, int y, TTF_Font* font, SDL_Color color, bool centered);
SDL_Texture* createBarrierTexture(SDL_Renderer* renderer);
bool checkCollision(float x1, float y1, int w1, int h1, float x2, float y2, int w2, int h2);
void addParticle(Game* game, float x, float y, Uint8 r, Uint8 g, Uint8 b);
void updateParticles(Game* game, float deltaTime);
void renderParticles(Game* game);
SDL_Texture* createRetroCarTexture(SDL_Renderer* renderer, CarColor color);
void resetGame(Game* game);
void calculateCarDimensions(Game* game, Entity* entity);
SDL_Texture* loadTextureWithFallback(Game* game, const char* filename, CarColor fallbackColor, int* outWidth, int* outHeight);
bool fileExists(const char* filename);
Mix_Chunk* loadSoundWithFallback(const char* filename);
Mix_Music* loadMusicWithFallback(const char* filename);
void drawLinearSpeedometer(Game* game, int x, int y);
void loadPlayerCarFrames(Game* game, PlayerCarType carType);  // NEW: Function to load specific player car frames
void switchPlayerCar(Game* game, PlayerCarType newCarType);   // NEW: Switch player car function
TTF_Font* loadFontWithFallback(const char* filename, int size);  // NEW: Font loading with fallback

// NEW: Power system functions
void initPowerSystem(Game* game);
void updatePowerSystem(Game* game, float deltaTime);
void activatePower(Game* game);
void renderPowerUI(Game* game);
void loadPowerTextures(Game* game);
void cleanupPowerTextures(Game* game);

// NEW: Road environment functions
void initRoadSystem(Game* game);
void updateRoadSystem(Game* game, float deltaTime);
void changeRoadEnvironment(Game* game, RoadType newRoadType);
void renderRoadEnvironment(Game* game);
void renderRoadTransition(Game* game);

// Check if file exists
bool fileExists(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

// NEW: Function to load fonts with fallback
TTF_Font* loadFontWithFallback(const char* filename, int size) {
    char pathBuffer[256];
    const char* paths[] = {
        "assets/fonts/%s",  // First try assets/fonts/
        "%s"                // Then try direct path
    };

    for (int i = 0; i < 2; i++) {
        snprintf(pathBuffer, 256, paths[i], filename);
        if (fileExists(pathBuffer)) {
            TTF_Font* font = TTF_OpenFont(pathBuffer, size);
            if (font) {
                printf("Loaded font: %s (size: %d)\n", pathBuffer, size);
                return font;
            }
        }
    }

    // Fallback to Arial if Silkscreen not found
    printf("Failed to load font: %s, falling back to Arial\n", filename);
    TTF_Font* font = TTF_OpenFont("arial.ttf", size);
    if (!font) {
        font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", size);
    }
    return font;
}

Mix_Chunk* loadSoundWithFallback(const char* filename) {
    char pathBuffer[256];
    const char* paths[] = { "assets/sounds/%s", "%s" };

    for (int i = 0; i < 2; i++) {
        snprintf(pathBuffer, 256, paths[i], filename);
        if (fileExists(pathBuffer)) {
            return Mix_LoadWAV(pathBuffer);
        }
    }
    printf("Failed to load sound: %s\n", filename);
    return NULL;
}

Mix_Music* loadMusicWithFallback(const char* filename) {
    char pathBuffer[256];
    const char* paths[] = { "assets/sounds/%s", "%s" };

    for (int i = 0; i < 2; i++) {
        snprintf(pathBuffer, 256, paths[i], filename);
        if (fileExists(pathBuffer)) {
            return Mix_LoadMUS(pathBuffer);
        }
    }
    printf("Failed to load music: %s\n", filename);
    return NULL;
}

SDL_Texture* loadTextureWithFallback(Game* game, const char* filename, CarColor fallbackColor, int* outWidth, int* outHeight) {
    char pathBuffer[256];
    const char* paths[] = { "assets/cars/%s", "%s" };
    SDL_Texture* texture = NULL;

    for (int i = 0; i < 2; i++) {
        snprintf(pathBuffer, 256, paths[i], filename);
        if (fileExists(pathBuffer)) {
            texture = IMG_LoadTexture(game->renderer, pathBuffer);
            if (texture) {
                if (outWidth && outHeight) {
                    SDL_QueryTexture(texture, NULL, NULL, outWidth, outHeight);
                }
                return texture;
            }
        }
    }

    if (outWidth) *outWidth = 70;
    if (outHeight) *outHeight = 120;
    return createRetroCarTexture(game->renderer, fallbackColor);
}

// NEW: Load power textures
void loadPowerTextures(Game* game) {
    // Create simple colored circle textures for power UI
    SDL_Surface* surface;

    // Power icon (gray)
    surface = SDL_CreateRGBSurface(0, 64, 64, 32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF);
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, 100, 100, 100, 200));
    game->powerIconTexture = SDL_CreateTextureFromSurface(game->renderer, surface);
    SDL_FreeSurface(surface);

    // Power ready (green)
    surface = SDL_CreateRGBSurface(0, 64, 64, 32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF);
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, 0, 255, 0, 200));
    game->powerReadyTexture = SDL_CreateTextureFromSurface(game->renderer, surface);
    SDL_FreeSurface(surface);

    // Power active (yellow)
    surface = SDL_CreateRGBSurface(0, 64, 64, 32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF);
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, 255, 255, 0, 200));
    game->powerActiveTexture = SDL_CreateTextureFromSurface(game->renderer, surface);
    SDL_FreeSurface(surface);

    // Power cooldown (red)
    surface = SDL_CreateRGBSurface(0, 64, 64, 32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF);
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, 255, 0, 0, 200));
    game->powerCooldownTexture = SDL_CreateTextureFromSurface(game->renderer, surface);
    SDL_FreeSurface(surface);
}

// NEW: Clean up power textures
void cleanupPowerTextures(Game* game) {
    if (game->powerIconTexture) SDL_DestroyTexture(game->powerIconTexture);
    if (game->powerReadyTexture) SDL_DestroyTexture(game->powerReadyTexture);
    if (game->powerActiveTexture) SDL_DestroyTexture(game->powerActiveTexture);
    if (game->powerCooldownTexture) SDL_DestroyTexture(game->powerCooldownTexture);
}

// NEW: Initialize power system
void initPowerSystem(Game* game) {
    game->player.activePower = POWER_NONE;
    game->player.powerTimer = 0.0f;
    game->player.cooldownTimer = 0.0f;
    game->player.powerReady = true;
    game->player.powerActive = false;
    game->player.phantomFlashCounter = 0;
    game->powerKeyPressed = false;
}

// NEW: Update power system
void updatePowerSystem(Game* game, float deltaTime) {
    Player* player = &game->player;

    // Update timers
    if (player->powerActive) {
        player->powerTimer -= deltaTime;
        if (player->powerTimer <= 0.0f) {
            player->powerActive = false;
            player->activePower = POWER_NONE;
            player->cooldownTimer = 30.0f; // 30 second cooldown
            player->powerReady = false;
        }

        // For phantom mode: flash effect
        if (player->activePower == POWER_PHANTOM) {
            player->phantomFlashCounter++;
        }
    }

    if (!player->powerReady && player->cooldownTimer > 0.0f) {
        player->cooldownTimer -= deltaTime;
        if (player->cooldownTimer <= 0.0f) {
            player->powerReady = true;
            player->cooldownTimer = 0.0f;
        }
    }
}

// NEW: Initialize road system
void initRoadSystem(Game* game) {
    // Define road colors for different environments
    // Normal road
    game->normalRoadColor = (SDL_Color){50, 50, 60, 255};
    game->normalLineColor = (SDL_Color){200, 200, 100, 255};

    // Snowy/ice road
    game->snowyRoadColor = (SDL_Color){220, 240, 255, 255};
    game->snowyLineColor = (SDL_Color){255, 255, 255, 255};

    // Desert road
    game->desertRoadColor = (SDL_Color){210, 180, 140, 255};
    game->desertLineColor = (SDL_Color){255, 215, 0, 255};

    // Start with normal road
    game->currentRoad = ROAD_NORMAL;
    game->currentRoadColor = game->normalRoadColor;
    game->currentLineColor = game->normalLineColor;
    game->targetRoadColor = game->normalRoadColor;
    game->targetLineColor = game->normalLineColor;

    // Set timers
    game->roadChangeTimer = 30.0f; // Change every 30 seconds
    game->roadTransitionTimer = 0.0f;
    game->roadTransitioning = false;
}

// NEW: Update road system
void updateRoadSystem(Game* game, float deltaTime) {
    if (game->state != STATE_PLAYING) return;

    // Update road change timer
    game->roadChangeTimer -= deltaTime;

    if (game->roadChangeTimer <= 0.0f && !game->roadTransitioning) {
        // Start transition to next road environment
        game->roadTransitioning = true;
        game->roadTransitionTimer = 2.0f; // 2 second transition

        // Determine next road type in sequence: Normal -> Snowy -> Normal -> Desert -> repeat
        RoadType nextRoad;
        switch(game->currentRoad) {
            case ROAD_NORMAL:
                // Check if we should go to snowy or desert
                // Alternate between snowy and desert each time
                if (rand() % 2 == 0) {
                    nextRoad = ROAD_SNOWY;
                } else {
                    nextRoad = ROAD_DESERT;
                }
                break;
            case ROAD_SNOWY:
            case ROAD_DESERT:
                nextRoad = ROAD_NORMAL;
                break;
            default:
                nextRoad = ROAD_NORMAL;
                break;
        }

        // Set target colors
        switch(nextRoad) {
            case ROAD_SNOWY:
                game->targetRoadColor = game->snowyRoadColor;
                game->targetLineColor = game->snowyLineColor;
                break;
            case ROAD_DESERT:
                game->targetRoadColor = game->desertRoadColor;
                game->targetLineColor = game->desertLineColor;
                break;
            case ROAD_NORMAL:
            default:
                game->targetRoadColor = game->normalRoadColor;
                game->targetLineColor = game->normalLineColor;
                break;
        }

        game->currentRoad = nextRoad;
        game->roadChangeTimer = 30.0f; // Reset timer for next change
    }

    // Handle transition
    if (game->roadTransitioning) {
        game->roadTransitionTimer -= deltaTime;

        float t = 1.0f - (game->roadTransitionTimer / 2.0f);
        if (t > 1.0f) t = 1.0f;

        // Smooth transition using ease-in-out
        float eased = t < 0.5f ? 2.0f * t * t : 1.0f - pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;

        // Interpolate colors
        game->currentRoadColor.r = game->normalRoadColor.r + (Uint8)((game->targetRoadColor.r - game->normalRoadColor.r) * eased);
        game->currentRoadColor.g = game->normalRoadColor.g + (Uint8)((game->targetRoadColor.g - game->normalRoadColor.g) * eased);
        game->currentRoadColor.b = game->normalRoadColor.b + (Uint8)((game->targetRoadColor.b - game->normalRoadColor.b) * eased);

        game->currentLineColor.r = game->normalLineColor.r + (Uint8)((game->targetLineColor.r - game->normalLineColor.r) * eased);
        game->currentLineColor.g = game->normalLineColor.g + (Uint8)((game->targetLineColor.g - game->normalLineColor.g) * eased);
        game->currentLineColor.b = game->normalLineColor.b + (Uint8)((game->targetLineColor.b - game->normalLineColor.b) * eased);

        if (game->roadTransitionTimer <= 0.0f) {
            game->roadTransitioning = false;
            game->currentRoadColor = game->targetRoadColor;
            game->currentLineColor = game->targetLineColor;
        }
    }
}

// NEW: Render road environment
void renderRoadEnvironment(Game* game) {
    // Draw the road background
    SDL_SetRenderDrawColor(game->renderer,
                          game->currentRoadColor.r,
                          game->currentRoadColor.g,
                          game->currentRoadColor.b,
                          game->currentRoadColor.a);
    SDL_Rect road = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &road);

    // Draw lane markers
    SDL_SetRenderDrawColor(game->renderer,
                          game->currentLineColor.r,
                          game->currentLineColor.g,
                          game->currentLineColor.b,
                          game->currentLineColor.a);

    for (int i = 1; i < NUM_LANES; i++) {
        int x = i * LANE_WIDTH;
        for (int y = ((int)game->roadOffset % 80) - 80; y < SCREEN_HEIGHT; y += 80) {
            SDL_Rect line = {x - 2, y, 4, 40};
            SDL_RenderFillRect(game->renderer, &line);
        }
    }

    // Draw road environment specific details
    switch(game->currentRoad) {
        case ROAD_SNOWY:
            // Draw occasional snowflakes as particles
            if (rand() % 100 < 5) {
                addParticle(game, rand() % SCREEN_WIDTH, 0, 255, 255, 255);
            }
            break;

        case ROAD_DESERT:
            // Draw occasional dust/sand particles
            if (rand() % 100 < 5) {
                addParticle(game, rand() % SCREEN_WIDTH, 0, 210, 180, 140);
            }
            break;

        case ROAD_NORMAL:
        default:
            // Normal road has occasional exhaust particles
            if (rand() % 2 == 0) {
                addParticle(game, game->player.x - 15 + rand() % 30,
                           game->player.y + game->player.height/2 + 10,
                           100, 100, 150);
            }
            break;
    }
}

// NEW: Render road transition effect
void renderRoadTransition(Game* game) {
    if (!game->roadTransitioning) return;

    float t = 1.0f - (game->roadTransitionTimer / 2.0f);

    // Add transition particles
    if (rand() % 3 == 0) {
        switch(game->currentRoad) {
            case ROAD_SNOWY:
                addParticle(game, rand() % SCREEN_WIDTH, rand() % SCREEN_HEIGHT,
                           255, 255, 255);
                break;
            case ROAD_DESERT:
                addParticle(game, rand() % SCREEN_WIDTH, rand() % SCREEN_HEIGHT,
                           210, 180, 140);
                break;
            default:
                break;
        }
    }
}

// NEW: Activate power based on current car type
void activatePower(Game* game) {
    Player* player = &game->player;

    if (!player->powerReady || player->powerActive) return;

    player->powerActive = true;
    player->powerTimer = 3.0f; // All powers last 3 seconds
    player->powerReady = false;

    switch(game->player.carType) {
        case PLAYER_CAR_RED:
            player->activePower = POWER_DOUBLE_POINTS;
            printf("DOUBLE POINTS ACTIVATED!\n");
            // Visual feedback
            for(int i = 0; i < 20; i++) {
                addParticle(game, player->x, player->y, 255, 50, 50);
            }
            break;

        case PLAYER_CAR_BLUE:
            player->activePower = POWER_SLOW_MO;
            printf("SLOW MOTION ACTIVATED!\n");
            // Visual feedback
            for(int i = 0; i < 20; i++) {
                addParticle(game, player->x, player->y, 50, 100, 255);
            }
            break;

        case PLAYER_CAR_BLACK_SPORT:
            player->activePower = POWER_PHANTOM;
            player->phantomFlashCounter = 0;
            printf("PHANTOM MODE ACTIVATED!\n");
            // Visual feedback
            for(int i = 0; i < 30; i++) {
                addParticle(game, player->x, player->y, 200, 200, 200);
            }
            break;
    }
}

// NEW: Render power UI (WITHOUT overlapping text)
void renderPowerUI(Game* game) {
    Player* player = &game->player;
    int uiX = SCREEN_WIDTH - 100;
    int uiY = 100;

    // Draw power icon background
    SDL_Rect iconRect = {uiX, uiY, 64, 64};

    // Choose texture based on power state
    SDL_Texture* currentTexture = game->powerIconTexture;

    if (player->powerActive) {
        currentTexture = game->powerActiveTexture;
    } else if (player->powerReady) {
        currentTexture = game->powerReadyTexture;
    } else {
        currentTexture = game->powerCooldownTexture;
    }

    SDL_RenderCopy(game->renderer, currentTexture, NULL, &iconRect);

    // Draw power type indicator inside
    SDL_Color powerColor;
    const char* powerText = "";

    switch(player->carType) {
        case PLAYER_CAR_RED:
            powerColor = (SDL_Color){255, 50, 50, 255};
            powerText = "2X";
            break;
        case PLAYER_CAR_BLUE:
            powerColor = (SDL_Color){50, 100, 255, 255};
            powerText = "SLOW";
            break;
        case PLAYER_CAR_BLACK_SPORT:
            powerColor = (SDL_Color){200, 200, 200, 255};
            powerText = "PH";
            break;
    }

    // If power is active, show timer
    if (player->powerActive) {
        char timerText[16];
        sprintf(timerText, "%.1f", player->powerTimer);
        renderText(game, timerText, uiX + 32, uiY + 70, game->smallFont, powerColor, true);
    }

    // Draw power type text
    renderText(game, powerText, uiX + 32, uiY + 32, game->smallFont, powerColor, true);

    // Draw cooldown indicator
    if (!player->powerReady && player->cooldownTimer > 0.0f) {
        float cooldownPercent = player->cooldownTimer / 30.0f;
        int cooldownHeight = (int)(64 * cooldownPercent);
        SDL_Rect cooldownRect = {uiX, uiY + (64 - cooldownHeight), 64, cooldownHeight};
        SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 100);
        SDL_RenderFillRect(game->renderer, &cooldownRect);

        // Show cooldown time
        char cdText[16];
        sprintf(cdText, "%.0f", player->cooldownTimer);
        renderText(game, cdText, uiX + 32, uiY - 20, game->smallFont, (SDL_Color){255, 100, 100, 255}, true);
    }

    // NOTE: Removed the overlapping "SHIFT POWER" text as requested
    // The colored square alone indicates power status:
    // - GREEN: Power ready
    // - YELLOW: Power active
    // - RED: Power on cooldown
}

// NEW: Function to load player car frames
void loadPlayerCarFrames(Game* game, PlayerCarType carType) {
    char filenameBuffer[256];
    SDL_Texture** targetFrames;
    const char* baseName;
    CarColor fallbackColor;

    switch(carType) {
        case PLAYER_CAR_BLUE:
            targetFrames = game->playerBlueFrames;
            baseName = "Blue_MUSCLECAR_CLEAN_ALL_%03d.png";
            fallbackColor = CAR_BLUE;
            break;
        case PLAYER_CAR_BLACK_SPORT:
            targetFrames = game->playerBlackSportFrames;
            baseName = "Black_SPORT_CLEAN_ALL_%03d.png";
            fallbackColor = CAR_BLACK;
            break;
        default: // PLAYER_CAR_RED
            targetFrames = game->playerRedFrames;
            baseName = "Red_MUSCLECAR_CLEAN_ALL_%03d.png";
            fallbackColor = CAR_RED;
            break;
    }

    int playerTexWidth = 0, playerTexHeight = 0;

    for (int i = 0; i < PLAYER_FRAMES; i++) {
        snprintf(filenameBuffer, 256, baseName, i);
        int w, h;
        targetFrames[i] = loadTextureWithFallback(game, filenameBuffer, fallbackColor, &w, &h);

        if (i == 36 || (i == 0 && playerTexWidth == 0)) {
            playerTexWidth = w;
            playerTexHeight = h;
        }
        if (!targetFrames[i] && i > 0) {
            targetFrames[i] = targetFrames[0];
        }
    }

    // Set default texture to frame 36 if available
    if (carType == game->player.carType) {
        if (targetFrames[36]) {
            game->playerTexture = targetFrames[36];
        } else if (targetFrames[0]) {
            game->playerTexture = targetFrames[0];
        }

        // Update player dimensions
        game->player.originalWidth = playerTexWidth;
        game->player.originalHeight = playerTexHeight;
        float playerScale = 2.6f;
        game->player.width = (int)(playerTexWidth * playerScale);
        game->player.height = (int)(playerTexHeight * playerScale);
    }
}

// NEW: Function to switch player car


void switchPlayerCar(Game* game, PlayerCarType newCarType) {
    game->player.carType = newCarType;

    // Load frames for the new car if not already loaded
    if (!game->playerRedFrames[0]) {
        loadPlayerCarFrames(game, PLAYER_CAR_RED);
    }

    switch(newCarType) {
        case PLAYER_CAR_BLUE:
            if (!game->playerBlueFrames[0]) {
                loadPlayerCarFrames(game, PLAYER_CAR_BLUE);
            }
            break;
        case PLAYER_CAR_BLACK_SPORT:
            if (!game->playerBlackSportFrames[0]) {
                loadPlayerCarFrames(game, PLAYER_CAR_BLACK_SPORT);
            }
            break;
    }

    // Set the current texture
    SDL_Texture** currentFrames;
    switch(newCarType) {
        case PLAYER_CAR_BLUE:
            currentFrames = game->playerBlueFrames;
            break;
        case PLAYER_CAR_BLACK_SPORT:
            currentFrames = game->playerBlackSportFrames;
            break;
        default:
            currentFrames = game->playerRedFrames;
            break;
    }

    if (currentFrames[36]) {
        game->playerTexture = currentFrames[36];
    } else if (currentFrames[0]) {
        game->playerTexture = currentFrames[0];
    }

    // Update player dimensions
    if (game->playerTexture) {
        int texWidth, texHeight;
        SDL_QueryTexture(game->playerTexture, NULL, NULL, &texWidth, &texHeight);
        game->player.originalWidth = texWidth;
        game->player.originalHeight = texHeight;
        float playerScale = 2.6f;
        game->player.width = (int)(texWidth * playerScale);
        game->player.height = (int)(texHeight * playerScale);
    }
}

void resetGame(Game* game) {
    game->player.lane = 2;
    game->player.x = getLaneX(2);

    // Use the current car type's frames
    SDL_Texture** currentFrames;
    switch(game->player.carType) {
        case PLAYER_CAR_BLUE:
            currentFrames = game->playerBlueFrames;
            break;
        case PLAYER_CAR_BLACK_SPORT:
            currentFrames = game->playerBlackSportFrames;
            break;
        default:
            currentFrames = game->playerRedFrames;
            break;
    }

    if (currentFrames[36]) {
        game->playerTexture = currentFrames[36];
    } else if (currentFrames[0]) {
        game->playerTexture = currentFrames[0];
    }

    if (game->playerTexture) {
        int texWidth, texHeight;
        SDL_QueryTexture(game->playerTexture, NULL, NULL, &texWidth, &texHeight);
        game->player.originalWidth = texWidth;
        game->player.originalHeight = texHeight;
        float scale = 2.6f;
        game->player.width = (int)(texWidth * scale);
        game->player.height = (int)(texHeight * scale);
    } else {
        game->player.width = (int)(80 * 2.6f);
        game->player.height = (int)(140 * 2.6f);
        game->player.originalWidth = 80;
        game->player.originalHeight = 140;
    }

    game->player.y = (float)(SCREEN_HEIGHT - game->player.height / 2 - 40);
    game->player.isAnimating = false;
    game->player.isTurning = false; // NEW: Initialize turning state
    game->player.animationOffset = 0;
    game->score = 0;
    game->numEntities = 0;
    game->roadOffset = 0;
    game->timeScale = 1.0f;
    game->displaySpeed = 60.0f; // Reset display speed
    game->gameTimer = 0.0f; // Reset timer
    game->particleCount = 0;
    game->menuFade = 0;
    game->fading = false;
    game->animationTimer = 0;
    game->engineVolume = 0.0f;
    game->shakeIntensity = 0.0f;
    game->shakeTimer = 0.0f;

    game->isChasing = false;
    game->chaseTimer = 0.0f;

    game->showStartPolice = false;

    if (game->engineSound && game->currentChannel != -1) {
        Mix_HaltChannel(game->currentChannel);
        game->currentChannel = -1;
    }

    for (int i = 0; i < 50; i++) game->entities[i].active = false;
    for (int i = 0; i < 100; i++) game->particles[i].life = 0;

    // NEW: Initialize power system
    initPowerSystem(game);

    // NEW: Initialize road system
    initRoadSystem(game);
}

void calculateCarDimensions(Game* game, Entity* entity) {
    if (entity->type == ENTITY_BARRIER) {
        entity->width = (int)(60 * 2.6f);
        entity->height = (int)(20 * 2.6f);
        entity->originalWidth = 60;
        entity->originalHeight = 20;
        return;
    }

    int carType = entity->type;
    float carScale = 2.6f;

    if (carType >= 0 && carType < NUM_NPC_TYPES && game->carTextures[carType]) {
        int texWidth, texHeight;
        SDL_QueryTexture(game->carTextures[carType], NULL, NULL, &texWidth, &texHeight);

        if (carType == ENTITY_CAR_BUS || carType == ENTITY_CAR_LIMO) {
            carScale = 3.0f;
        } else if (carType == ENTITY_CAR_FIRETRUCK) {
            carScale = 3.2f;
        } else if (carType == ENTITY_CAR_SPORT) {
            carScale = 2.4f;
        }

        entity->width = (int)(texWidth * carScale);
        entity->height = (int)(texHeight * carScale);
        entity->originalWidth = texWidth;
        entity->originalHeight = texHeight;
    } else {
        entity->width = (int)(70 * carScale);
        entity->height = (int)(120 * carScale);
    }
}

SDL_Texture* createRetroCarTexture(SDL_Renderer* renderer, CarColor color) {
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 70, 120);
    SDL_SetRenderTarget(renderer, texture);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);

    Uint8 r, g, b;
    switch(color) {
        case CAR_RED:    r=255; g=50;  b=50;  break;
        case CAR_BLUE:   r=50;  g=100; b=255; break;
        case CAR_GREEN:  r=50;  g=255; b=50;  break;
        case CAR_YELLOW: r=255; g=255; b=50;  break;
        case CAR_PURPLE: r=200; g=50;  b=255; break;
        case CAR_ORANGE: r=255; g=150; b=50;  break;
        case CAR_BLACK:  r=30;  g=30;  b=30;  break;
        default:         r=200; g=200; b=200; break;
    }

    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_Rect body = {10, 20, 50, 80};
    SDL_RenderFillRect(renderer, &body);
    SDL_SetRenderTarget(renderer, NULL);
    return texture;
}

bool initSDL(Game* game) {
    printf("=== INITIALIZING SDL ===\n");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) return false;
    if (TTF_Init() < 0) return false;

    game->window = SDL_CreateWindow("Highway Rush", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!game->window) return false;
    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!game->renderer) return false;

    // Initialize MP3 support specifically
    int mixFlags = MIX_INIT_MP3;
    if ((Mix_Init(mixFlags) & mixFlags) != mixFlags) {
        printf("Mix_Init: Failed to init MP3 support! Error: %s\n", Mix_GetError());
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) printf("Mixer Error: %s\n", Mix_GetError());
    Mix_AllocateChannels(16);

    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) printf("SDL_image Init Error: %s\n", IMG_GetError());

    printf("=== LOADING ASSETS ===\n");

    // Load Silkscreen fonts with fallback to Arial
    printf("Loading Silkscreen fonts...\n");
    game->titleFont = loadFontWithFallback("slkscreb.ttf", 48);  // Silkscreen Bold Extended for titles
    game->font = loadFontWithFallback("slkscrb.ttf", 24);        // Silkscreen Bold for regular text
    game->scoreFont = loadFontWithFallback("slkscreb.ttf", 32);  // Silkscreen Bold Extended for score
    game->smallFont = loadFontWithFallback("slkscr.ttf", 20);    // Silkscreen Regular for small text

    // If any font failed to load, use a simple fallback
    if (!game->titleFont) {
        printf("Warning: Failed to load title font, using default\n");
        game->titleFont = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 48);
    }
    if (!game->font) {
        printf("Warning: Failed to load regular font, using default\n");
        game->font = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 24);
    }
    if (!game->scoreFont) {
        printf("Warning: Failed to load score font, using default\n");
        game->scoreFont = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 32);
    }
    if (!game->smallFont) {
        printf("Warning: Failed to load small font, using default\n");
        game->smallFont = TTF_OpenFont("C:/Windows/Fonts/arial.ttf", 20);
    }

    game->shiftSound = loadSoundWithFallback("shift.wav");
    game->crashSound = loadSoundWithFallback("crash.wav");
    game->engineSound = loadSoundWithFallback("engine.wav");
    game->scoreSound = loadSoundWithFallback("score.wav");
    game->barrierSound = loadSoundWithFallback("barrier.wav");
    game->menuMusic = loadMusicWithFallback("menu.wav");

    if (game->shiftSound) Mix_VolumeChunk(game->shiftSound, 40);
    if (game->crashSound) Mix_VolumeChunk(game->crashSound, 70);
    if (game->engineSound) Mix_VolumeChunk(game->engineSound, 30);
    if (game->scoreSound) Mix_VolumeChunk(game->scoreSound, 50);
    if (game->barrierSound) Mix_VolumeChunk(game->barrierSound, 60);

    // Make sure music volume is audible
    Mix_VolumeMusic(64);

    // Initialize player with default car (red)
    game->player.carType = PLAYER_CAR_RED;

    // Load red car frames
    printf("\n=== LOADING RED MUSCLE CAR FRAMES (000-047) ===\n");
    loadPlayerCarFrames(game, PLAYER_CAR_RED);

    // Set default player texture
    if (game->playerRedFrames[36]) {
        game->playerTexture = game->playerRedFrames[36];
    } else if (game->playerRedFrames[0]) {
        game->playerTexture = game->playerRedFrames[0];
    }

    // Set player dimensions
    if (game->playerTexture) {
        int texWidth, texHeight;
        SDL_QueryTexture(game->playerTexture, NULL, NULL, &texWidth, &texHeight);
        game->player.originalWidth = texWidth;
        game->player.originalHeight = texHeight;
        float playerScale = 2.6f;
        game->player.width = (int)(texWidth * playerScale);
        game->player.height = (int)(texHeight * playerScale);
    }

    printf("\n=== LOADING NPC CAR TEXTURES ===\n");
    const char* carFiles[NUM_NPC_TYPES] = {
        "car_red.png", "car_police.png", "car_green.png", "car_yellow.png", "car_purple.png",
        "car_taxi.png", "car_blue.png", "car_black.png", "car_white.png", "car_truck.png",
        "car_suv.png", "car_coupe.png", "car_ambulance.png", "car_firetruck.png", "car_bus.png",
        "car_pickup.png", "car_van.png", "car_limo.png", "car_sport_green.png"
    };

    CarColor fallbackColors[NUM_NPC_TYPES] = {
        CAR_RED, CAR_POLICE, CAR_GREEN, CAR_YELLOW, CAR_PURPLE, CAR_YELLOW,
        CAR_BLUE, CAR_BLACK, CAR_WHITE, CAR_WHITE, CAR_BLUE, CAR_GREEN,
        CAR_WHITE, CAR_RED, CAR_YELLOW, CAR_BLUE, CAR_WHITE, CAR_BLACK, CAR_GREEN
    };

    for (int i = 0; i < NUM_NPC_TYPES; i++) {
        int texWidth, texHeight;
        game->carTextures[i] = loadTextureWithFallback(game, carFiles[i], fallbackColors[i], &texWidth, &texHeight);
    }

    game->barrierTexture = createBarrierTexture(game->renderer);

    // NEW: Load power textures
    loadPowerTextures(game);

    // NEW: Initialize road system
    initRoadSystem(game);

    // Initialize car selection variables
    game->selectedCarIndex = 0;
    game->carSelectTimer = 0.0f;
    game->carSelectConfirmed = false;

    // START AT SPLASH SCREEN
    game->state = STATE_SPLASH;
    game->splashTimer = 0.0f;
    game->splashAlpha = 0.0f;

    game->bestScore = 0;
    game->currentChannel = -1;
    resetGame(game);
    return true;
}

SDL_Texture* createBarrierTexture(SDL_Renderer* renderer) {
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 60, 20);
    SDL_SetRenderTarget(renderer, texture);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    int stripeWidth = 12;
    int thickness = 8;
    for (int i = -60; i < 60; i += stripeWidth) {
        if ((i / stripeWidth) % 2 == 0) SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        else SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255);
        for (int t = 0; t < thickness; t++) SDL_RenderDrawLine(renderer, i + t, 0, i + 60 + t, 20);
    }
    SDL_SetRenderTarget(renderer, NULL);
    return texture;
}

void addParticle(Game* game, float x, float y, Uint8 r, Uint8 g, Uint8 b) {
    if (game->particleCount >= 100) return;
    Particle* p = &game->particles[game->particleCount++];
    p->x = x; p->y = y;
    p->vx = (rand() % 100 - 50) / 10.0f;
    p->vy = -(rand() % 30 + 20) / 10.0f;
    p->life = 1.0f;
    p->r = r; p->g = g; p->b = b; p->a = 255;
    p->size = rand() % 5 + 3;
}

void updateParticles(Game* game, float deltaTime) {
    for (int i = 0; i < game->particleCount; i++) {
        Particle* p = &game->particles[i];
        p->x += p->vx * deltaTime * 60.0f;
        p->y += p->vy * deltaTime * 60.0f;
        p->vy += 0.2f * deltaTime * 60.0f;
        p->life -= 0.5f * deltaTime * 60.0f;
        p->a = (Uint8)(255 * p->life);
    }
    int writeIndex = 0;
    for (int i = 0; i < game->particleCount; i++) {
        if (game->particles[i].life > 0) game->particles[writeIndex++] = game->particles[i];
    }
    game->particleCount = writeIndex;
}

void renderParticles(Game* game) {
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < game->particleCount; i++) {
        Particle* p = &game->particles[i];
        SDL_SetRenderDrawColor(game->renderer, p->r, p->g, p->b, p->a);
        SDL_Rect rect = { (int)(p->x - p->size/2), (int)(p->y - p->size/2), (int)p->size, (int)p->size };
        SDL_RenderFillRect(game->renderer, &rect);
    }
}

void closeSDL(Game* game) {
    // Standard cleanup
    for (int i = 0; i < PLAYER_FRAMES; i++) {
        if (game->playerRedFrames[i] && game->playerRedFrames[i] != game->playerRedFrames[0]) {
            SDL_DestroyTexture(game->playerRedFrames[i]);
        }
        if (game->playerBlueFrames[i] && game->playerBlueFrames[i] != game->playerBlueFrames[0]) {
            SDL_DestroyTexture(game->playerBlueFrames[i]);
        }
        if (game->playerBlackSportFrames[i] && game->playerBlackSportFrames[i] != game->playerBlackSportFrames[0]) {
            SDL_DestroyTexture(game->playerBlackSportFrames[i]);
        }
    }
    if (game->playerRedFrames[0]) SDL_DestroyTexture(game->playerRedFrames[0]);
    if (game->playerBlueFrames[0]) SDL_DestroyTexture(game->playerBlueFrames[0]);
    if (game->playerBlackSportFrames[0]) SDL_DestroyTexture(game->playerBlackSportFrames[0]);

    for (int i = 0; i < NUM_NPC_TYPES; i++) if (game->carTextures[i]) SDL_DestroyTexture(game->carTextures[i]);
    if (game->barrierTexture) SDL_DestroyTexture(game->barrierTexture);
    if (game->font) TTF_CloseFont(game->font);
    if (game->titleFont) TTF_CloseFont(game->titleFont);
    if (game->scoreFont) TTF_CloseFont(game->scoreFont);
    if (game->smallFont) TTF_CloseFont(game->smallFont);

    // NEW: Cleanup power textures
    cleanupPowerTextures(game);

    if (game->shiftSound) Mix_FreeChunk(game->shiftSound);
    if (game->crashSound) Mix_FreeChunk(game->crashSound);
    if (game->engineSound) Mix_FreeChunk(game->engineSound);
    if (game->scoreSound) Mix_FreeChunk(game->scoreSound);
    if (game->barrierSound) Mix_FreeChunk(game->barrierSound);
    if (game->menuMusic) Mix_FreeMusic(game->menuMusic);
    if (game->renderer) SDL_DestroyRenderer(game->renderer);
    if (game->window) SDL_DestroyWindow(game->window);
    IMG_Quit(); TTF_Quit(); Mix_CloseAudio(); SDL_Quit();
}

int getLaneX(int lane) { return lane * LANE_WIDTH + LANE_WIDTH / 2; }

void renderText(Game* game, const char* text, int x, int y, TTF_Font* font, SDL_Color color, bool centered) {
    if (!font) return;
    SDL_Surface* surface = TTF_RenderText_Blended(font, text, color);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(game->renderer, surface);
    SDL_Rect destRect = {x, y, surface->w, surface->h};
    if (centered) destRect.x = x - surface->w / 2;
    SDL_RenderCopy(game->renderer, texture, NULL, &destRect);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

bool checkCollision(float x1, float y1, int w1, int h1, float x2, float y2, int w2, int h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

void handleEvents(Game* game, bool* running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) *running = false;

        // Key press handling
        if (e.type == SDL_KEYDOWN) {
            switch (e.key.keysym.sym) {
                case SDLK_ESCAPE:
                    if (game->state == STATE_PLAYING) {
                        game->state = STATE_MENU;
                        game->engineVolume = 0.0f;
                        if (game->engineSound && game->currentChannel != -1) Mix_HaltChannel(game->currentChannel);
                        if (game->menuMusic) Mix_PlayMusic(game->menuMusic, -1);
                    } else if (game->state == STATE_CAR_SELECT) {
                        game->state = STATE_MENU;  // Go back to main menu
                    }
                    break;
                case SDLK_SPACE:
                    if (game->state == STATE_MENU) {
                        // Go to car selection instead of starting directly
                        game->state = STATE_CAR_SELECT;
                        game->selectedCarIndex = (int)game->player.carType;
                        game->carSelectTimer = 0.0f;
                        game->carSelectConfirmed = false;
                    } else if (game->state == STATE_CAR_SELECT) {
                        // Confirm car selection and start game
                        game->carSelectConfirmed = true;
                    } else if (game->state == STATE_GAMEOVER) {
                        game->state = STATE_MENU;
                        game->fading = false;
                        game->menuFade = 0;
                        if (game->menuMusic) Mix_PlayMusic(game->menuMusic, -1);
                    } else if (game->state == STATE_SPLASH) {
                        // Skip splash screen
                        game->state = STATE_MENU;
                        if (game->menuMusic) Mix_PlayMusic(game->menuMusic, -1);
                    }
                    break;
                case SDLK_LEFT:
                    if (game->state == STATE_CAR_SELECT && !game->carSelectConfirmed) {
                        game->selectedCarIndex--;
                        if (game->selectedCarIndex < 0) game->selectedCarIndex = NUM_PLAYER_CARS - 1;
                        game->carSelectTimer = 0.0f;
                        if (game->shiftSound) Mix_PlayChannel(-1, game->shiftSound, 0);
                    } else if (game->state == STATE_PLAYING && game->player.lane > 0) {
                        game->player.lane--;
                        if (game->shiftSound) Mix_PlayChannel(-1, game->shiftSound, 0);
                    }
                    break;
                case SDLK_RIGHT:
                    if (game->state == STATE_CAR_SELECT && !game->carSelectConfirmed) {
                        game->selectedCarIndex++;
                        if (game->selectedCarIndex >= NUM_PLAYER_CARS) game->selectedCarIndex = 0;
                        game->carSelectTimer = 0.0f;
                        if (game->shiftSound) Mix_PlayChannel(-1, game->shiftSound, 0);
                    } else if (game->state == STATE_PLAYING && game->player.lane < NUM_LANES - 1) {
                        game->player.lane++;
                        if (game->shiftSound) Mix_PlayChannel(-1, game->shiftSound, 0);
                    }
                    break;
                // NEW: Power activation
                case SDLK_LSHIFT:  // Use left shift for power activation
                case SDLK_RSHIFT:  // Or right shift
                    if (game->state == STATE_PLAYING && !game->powerKeyPressed) {
                        activatePower(game);
                        game->powerKeyPressed = true;
                    }
                    break;
            }
        }

        // NEW: Key release handling for shift keys
        if (e.type == SDL_KEYUP) {
            switch (e.key.keysym.sym) {
                case SDLK_LSHIFT:
                case SDLK_RSHIFT:
                    game->powerKeyPressed = false;
                    break;
            }
        }
    }
}

void spawnEntity(Game* game) {
    if (game->numEntities >= 50) return;
    int lane = rand() % NUM_LANES;

    // Check if this lane already has a recent entity
    for (int i = 0; i < game->numEntities; i++) {
        Entity* checkEntity = &game->entities[i];
        if (checkEntity->active && checkEntity->lane == lane) {
            if (checkEntity->y < 400) return;
        }
    }

    // CRITICAL: Check if all other lanes are blocked at similar Y positions
    // This prevents creating an impossible situation
    int blockedLanes = 0;
    for (int checkLane = 0; checkLane < NUM_LANES; checkLane++) {
        if (checkLane == lane) continue; // Skip the lane we're trying to spawn in

        for (int i = 0; i < game->numEntities; i++) {
            Entity* e = &game->entities[i];
            if (e->active && e->lane == checkLane && e->y >= -200 && e->y <= 200) {
                blockedLanes++;
                break;
            }
        }
    }

    // If 4 other lanes are blocked, don't spawn - this would create a fully blocked road
    if (blockedLanes >= 4) return;

    Entity* e = &game->entities[game->numEntities++];
    e->lane = lane;
    e->x = getLaneX(e->lane);
    e->y = -300;
    e->active = true;
    e->chased = false;

    int typeSeed = rand() % 100;
    if (typeSeed < 5) e->type = ENTITY_CAR_POLICE;
    else if (typeSeed < 15) e->type = ENTITY_BARRIER;
    else e->type = (rand() % 17) + 2;

    e->speed = 4 + (rand() % 5);
    calculateCarDimensions(game, e);
}

void updateEntities(Game* game, float deltaTime) {
    int spawnChance = 50 - (game->score / 100);
    if (spawnChance < 10) spawnChance = 10;
    if (rand() % spawnChance == 0) spawnEntity(game);

    for (int i = 0; i < game->numEntities; i++) {
        Entity* e = &game->entities[i];
        if (!e->active) continue;

        e->y += e->speed * game->timeScale * deltaTime * 60.0f;

        if (e->type == ENTITY_CAR_POLICE && !e->chased) {
            if (e->y > game->player.y) {
                e->chased = true;
                game->isChasing = true;
                game->chaseTimer = 10.0f;
                if (game->shiftSound) Mix_PlayChannel(-1, game->shiftSound, 0);
                for(int k=0; k<30; k++) addParticle(game, e->x, e->y, 0, 0, 255);
            }
        }

        // Original hitbox scale (when centered)
        float hitboxScaleX = 0.4f, hitboxScaleY = 0.6f;

        // NEW: Slightly adjust hitbox height when turning
        // Instead of making it much smaller, just reduce it a bit
        if (game->player.isTurning) {
            hitboxScaleY = 0.5f; // Changed from 0.4f to 0.5f (just a little shorter)
            hitboxScaleX = 0.35f; // Also slightly narrower when turning
        }

        float pHitW = game->player.width * hitboxScaleX, pHitH = game->player.height * hitboxScaleY;
        float pHitX = game->player.x - (pHitW / 2.0f), pHitY = game->player.y - (pHitH / 2.0f);
        float eHitW = e->width * hitboxScaleX, eHitH = e->height * hitboxScaleY;
        float eHitX = e->x - (eHitW / 2.0f), eHitY = e->y - (eHitH / 2.0f);

        // MODIFIED: Check for phantom mode collision bypass
        if (checkCollision(pHitX, pHitY, (int)pHitW, (int)pHitH, eHitX, eHitY, (int)eHitW, (int)eHitH)) {
            // Check if phantom mode is active - if so, ignore collisions with cars (but not barriers)
            if (e->type != ENTITY_BARRIER &&
                game->player.activePower == POWER_PHANTOM &&
                game->player.powerActive) {
                // Phantom mode - pass through cars
                // Add visual effect
                if (rand() % 3 == 0) {
                    addParticle(game, e->x, e->y, 200, 200, 200);
                }
                continue; // Skip collision handling
            }

            // Original collision handling
            if (e->type == ENTITY_BARRIER) {
                game->score -= 50;
                if (game->score < 0) game->score = 0;
                e->active = false;
                if (game->barrierSound) Mix_PlayChannel(-1, game->barrierSound, 0);
                game->shakeIntensity = 15.0f;
                game->shakeTimer = 0.3f;
                for (int j = 0; j < 20; j++) addParticle(game, e->x, e->y, 255, 200, 0);
            } else {
                game->state = STATE_GAMEOVER;
                if (game->score > game->bestScore) game->bestScore = game->score;
                if (game->crashSound) Mix_PlayChannel(-1, game->crashSound, 0);
                if (game->engineSound && game->currentChannel != -1) Mix_HaltChannel(game->currentChannel);
                for (int j = 0; j < 50; j++) {
                    addParticle(game, e->x, e->y, 255, 100, 100);
                    addParticle(game, game->player.x, game->player.y, 255, 50, 50);
                }
            }
        }

        // MODIFIED: Score calculation with double points
        if (e->y > SCREEN_HEIGHT + 200) {
            e->active = false;
            if (e->type != ENTITY_BARRIER) {
                int points = 10;

                // Apply double points if red car power is active
                if (game->player.activePower == POWER_DOUBLE_POINTS && game->player.powerActive) {
                    points *= 2;
                }

                game->score += points;

                if (game->scoreSound && game->score % 100 == 0) Mix_PlayChannel(-1, game->scoreSound, 0);
            }
        }
    }

    // Clean up inactive entities
    int writeIndex = 0;
    for (int i = 0; i < game->numEntities; i++) {
        if (game->entities[i].active) {
            game->entities[writeIndex++] = game->entities[i];
        }
    }
    game->numEntities = writeIndex;
}
void updateGame(Game* game, float deltaTime) {
    if (game->state == STATE_SPLASH) {
        game->splashTimer += deltaTime;

        // 0-2s: Fade In
        if (game->splashTimer < 2.0f) {
            game->splashAlpha = (game->splashTimer / 2.0f) * 255.0f;
        }
        // 2-4s: Hold
        else if (game->splashTimer < 4.0f) {
            game->splashAlpha = 255.0f;
        }
        // 4-6s: Fade Out
        else if (game->splashTimer < 6.0f) {
            float fadeProgress = (game->splashTimer - 4.0f) / 2.0f;
            game->splashAlpha = 255.0f * (1.0f - fadeProgress);
        }
        // 6s: Finish
        else {
            game->state = STATE_MENU;
            if (game->menuMusic) Mix_PlayMusic(game->menuMusic, -1);
        }
        return;
    }

    updateParticles(game, deltaTime);
    if (game->shakeTimer > 0.0f) {
        game->shakeTimer -= deltaTime;
        if (game->shakeTimer < 0.0f) {
            game->shakeTimer = 0.0f;
            game->shakeIntensity = 0.0f;
        }
    }

    if (game->isChasing) {
        game->chaseTimer -= deltaTime;
        if (game->chaseTimer <= 0.0f) {
            game->isChasing = false;
            game->chaseTimer = 0.0f;
        }
    }

    if (game->state == STATE_CAR_SELECT) {
        game->carSelectTimer += deltaTime;

        // If car selection is confirmed, transition to start animation
        if (game->carSelectConfirmed) {
            // Update player car type based on selection
            PlayerCarType selectedCar = (PlayerCarType)game->selectedCarIndex;
            if (selectedCar != game->player.carType) {
                switchPlayerCar(game, selectedCar);
            }

            // Start the game
            game->fading = true;
            game->menuFade = 0;
            game->state = STATE_MENU;  // Will transition to start animation through fading logic
        }
    }

    if (game->state == STATE_MENU && game->fading) {
        game->menuFade += 0.02f * deltaTime * 60.0f;
        if (game->menuFade >= 1.0f) {
            resetGame(game);
            game->state = STATE_START_ANIMATION;
            game->animationTimer = 0;
            game->player.isAnimating = true;
            game->player.animationOffset = SCREEN_HEIGHT + 100;

            // Setup police car for start animation
            game->showStartPolice = true;
            game->startPoliceCar.lane = 2;
            game->startPoliceCar.x = getLaneX(2);
            game->startPoliceCar.y = SCREEN_HEIGHT - 300;
            game->startPoliceCar.type = ENTITY_CAR_POLICE;
            game->startPoliceCar.active = true;
            calculateCarDimensions(game, &game->startPoliceCar);
        }
    }
    if (game->state == STATE_START_ANIMATION) {
        game->animationTimer += deltaTime;
        float t = game->animationTimer / 2.0f;
        if (t > 1.0f) t = 1.0f;
        float eased = 1.0f - pow(1.0f - t, 3);
        float finalY = SCREEN_HEIGHT - game->player.height / 2.0f - 40.0f;
        float startY = SCREEN_HEIGHT + game->player.height;
        game->player.y = startY + (finalY - startY) * eased;
        if (t < 0.5f) game->engineVolume = t * 2.0f;

        // Check collision with police car
        if (game->showStartPolice && game->animationTimer > 0.5f && game->animationTimer < 1.5f) {
            float policeHitW = game->startPoliceCar.width * 0.4f;
            float policeHitH = game->startPoliceCar.height * 0.6f;
            float policeHitX = game->startPoliceCar.x - (policeHitW / 2.0f);
            float policeHitY = game->startPoliceCar.y - (policeHitH / 2.0f);

            float playerHitW = game->player.width * 0.4f;
            float playerHitH = game->player.height * 0.6f;
            float playerHitX = game->player.x - (playerHitW / 2.0f);
            float playerHitY = game->player.y - (playerHitH / 2.0f);

            if (checkCollision(playerHitX, playerHitY, (int)playerHitW, (int)playerHitH,
                             policeHitX, policeHitY, (int)policeHitW, (int)policeHitH)) {
                game->showStartPolice = false;
                if (game->crashSound) Mix_PlayChannel(-1, game->crashSound, 0);
                game->shakeIntensity = 10.0f;
                game->shakeTimer = 0.2f;
                // Particles from collision
                for (int j = 0; j < 30; j++) {
                    addParticle(game, game->startPoliceCar.x, game->startPoliceCar.y, 0, 0, 255);
                    addParticle(game, game->player.x, game->player.y, 255, 50, 50);
                }
            }
        }

        if (t >= 1.0f) {
            game->state = STATE_PLAYING;
            game->player.isAnimating = false;
            game->engineVolume = 1.0f;
            game->player.y = SCREEN_HEIGHT - game->player.height / 2.0f - 40.0f;
            game->player.animationOffset = 0;
            game->player.isTurning = false; // NEW: Initialize turning state
            game->showStartPolice = false;
            if (game->engineSound) {
                game->currentChannel = Mix_PlayChannel(-1, game->engineSound, -1);
                Mix_Volume(game->currentChannel, (int)(30 * game->engineVolume));
            }
        }
    }
    if (game->state == STATE_PLAYING) {
        // NEW: Update power system
        updatePowerSystem(game, deltaTime);

        // NEW: Update road system
        updateRoadSystem(game, deltaTime);

        // MODIFIED: Time scaling with slow motion power
        float baseTimeScale = 1.0f + (game->score / 100) * 0.1f;
        if (game->isChasing) baseTimeScale += 0.8f;

        // Apply slow motion effect
        if (game->player.activePower == POWER_SLOW_MO && game->player.powerActive) {
            baseTimeScale *= 0.3f; // Slow down to 30% speed
        }

        if (baseTimeScale > 4.0f) baseTimeScale = 4.0f;
        game->timeScale = baseTimeScale;

        // Update game timer
        game->gameTimer += deltaTime;

        // === SMOOTH DIAL LOGIC ===
        float targetSpeed = game->timeScale * 60.0f;
        game->displaySpeed += (targetSpeed - game->displaySpeed) * 2.0f * deltaTime;

        if (game->currentChannel != -1) Mix_Volume(game->currentChannel, (int)(30 * game->engineVolume * game->timeScale));

        game->roadOffset += 25 * game->timeScale * deltaTime * 60.0f;

        float targetX = getLaneX(game->player.lane);
        float diff = targetX - game->player.x;
        game->player.x += diff * 0.3f * deltaTime * 60.0f;

        int baseFrame = 36;
        int frameOffset = (int)(diff * 0.05f);
        if (frameOffset > 6) frameOffset = 6;
        if (frameOffset < -6) frameOffset = -6;
        int frameIndex = baseFrame + frameOffset;
        if (frameIndex >= PLAYER_FRAMES) frameIndex -= PLAYER_FRAMES;
        if (frameIndex < 0) frameIndex += PLAYER_FRAMES;

        // NEW: Determine if car is turning based on frame index
        // Frame 36 is looking straight up (centered), other frames indicate turning
        game->player.isTurning = (frameIndex != 36);

        // Get the correct frames array based on current car type
        SDL_Texture** currentFrames;
        switch(game->player.carType) {
            case PLAYER_CAR_BLUE:
                currentFrames = game->playerBlueFrames;
                break;
            case PLAYER_CAR_BLACK_SPORT:
                currentFrames = game->playerBlackSportFrames;
                break;
            default:
                currentFrames = game->playerRedFrames;
                break;
        }

        if (frameIndex >= 0 && frameIndex < PLAYER_FRAMES && currentFrames[frameIndex]) {
             game->playerTexture = currentFrames[frameIndex];
        }

        updateEntities(game, deltaTime);
    }
}
void renderSplash(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
    SDL_RenderClear(game->renderer);

    Uint8 alpha = (Uint8)game->splashAlpha;
    SDL_Color white = {255, 255, 255, alpha};
    SDL_Color cyan = {100, 255, 255, alpha};

    // Render "Created By"
    renderText(game, "PRESENTING", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 100, game->smallFont, cyan, true);

    // Render Names
    renderText(game, "Mokhles Hammami", SCREEN_WIDTH/2, SCREEN_HEIGHT/2, game->titleFont, white, true);
    renderText(game, "&", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 + 60, game->font, white, true);
    renderText(game, "Mohamed Arbi Ben Lakhal", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 + 100, game->titleFont, white, true);

    SDL_RenderPresent(game->renderer);
}

void renderMenu(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 40, 40, 50, 255);
    SDL_RenderClear(game->renderer);
    SDL_SetRenderDrawColor(game->renderer, 50, 50, 60, 255);
    SDL_Rect road = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &road);
    SDL_SetRenderDrawColor(game->renderer, 200, 200, 100, 255);
    for (int i = 1; i < NUM_LANES; i++) {
        int x = i * LANE_WIDTH;
        for (int y = ((int)game->roadOffset % 80) - 80; y < SCREEN_HEIGHT; y += 80) {
            SDL_Rect line = {x - 2, y, 4, 40};
            SDL_RenderFillRect(game->renderer, &line);
        }
    }
    game->roadOffset += 3;
    Uint8 alpha = game->fading ? (Uint8)(255 * (1.0f - game->menuFade)) : 255;
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, alpha * 0.6f);
    SDL_Rect overlay = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &overlay);

    if (!game->fading) {
        SDL_Color neonGreen = {100, 255, 100, 255}, cyan = {100, 255, 255, 255}, white = {255, 255, 255, 255};
        renderText(game, "HIGHWAY RUSH", SCREEN_WIDTH/2, 150, game->titleFont, neonGreen, true);
        renderText(game, "PRESS SPACE TO START", SCREEN_WIDTH/2, 350, game->font, cyan, true);
        char bestScoreText[64]; sprintf(bestScoreText, "BEST: %d", game->bestScore);
        renderText(game, bestScoreText, SCREEN_WIDTH/2, 450, game->font, white, true);
        renderText(game, "ARROW KEYS TO MOVE", SCREEN_WIDTH/2, 550, game->font, white, true);
        renderText(game, "ESC TO PAUSE", SCREEN_WIDTH/2, 600, game->font, white, true);
    }
    renderParticles(game);
    SDL_RenderPresent(game->renderer);
}

// NEW: Render car selection screen
void renderCarSelect(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 40, 40, 50, 255);
    SDL_RenderClear(game->renderer);

    // Draw animated background
    SDL_SetRenderDrawColor(game->renderer, 50, 50, 60, 255);
    SDL_Rect road = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &road);
    SDL_SetRenderDrawColor(game->renderer, 200, 200, 100, 255);
    for (int i = 1; i < NUM_LANES; i++) {
        int x = i * LANE_WIDTH;
        for (int y = ((int)game->roadOffset % 80) - 80; y < SCREEN_HEIGHT; y += 80) {
            SDL_Rect line = {x - 2, y, 4, 40};
            SDL_RenderFillRect(game->renderer, &line);
        }
    }
    game->roadOffset += 3;

    // Draw semi-transparent overlay
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 150);
    SDL_Rect overlay = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &overlay);

    SDL_Color neonGreen = {100, 255, 100, 255};
    SDL_Color cyan = {100, 255, 255, 255};
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color yellow = {255, 255, 100, 255};
    SDL_Color silver = {200, 200, 200, 255};

    // Title
    renderText(game, "SELECT YOUR CAR", SCREEN_WIDTH/2, 100, game->titleFont, neonGreen, true);

    // Car display area
    int carDisplayY = SCREEN_HEIGHT / 2 - 100;

    // Draw left arrow
    if (!game->carSelectConfirmed) {
        SDL_SetRenderDrawColor(game->renderer, 100, 255, 100, 200);
        SDL_RenderDrawLine(game->renderer, 200, carDisplayY + 100, 250, carDisplayY + 50);
        SDL_RenderDrawLine(game->renderer, 200, carDisplayY + 100, 250, carDisplayY + 150);
        SDL_RenderDrawLine(game->renderer, 250, carDisplayY + 50, 250, carDisplayY + 150);

        // Draw right arrow
        SDL_RenderDrawLine(game->renderer, SCREEN_WIDTH - 200, carDisplayY + 100, SCREEN_WIDTH - 250, carDisplayY + 50);
        SDL_RenderDrawLine(game->renderer, SCREEN_WIDTH - 200, carDisplayY + 100, SCREEN_WIDTH - 250, carDisplayY + 150);
        SDL_RenderDrawLine(game->renderer, SCREEN_WIDTH - 250, carDisplayY + 50, SCREEN_WIDTH - 250, carDisplayY + 150);
    }

    // Draw selected car
    SDL_Texture* carTexture = NULL;
    const char* carName = "";
    SDL_Color carNameColor = white;
    const char* powerDescription = "";
    SDL_Color powerDescColor = white;

    switch(game->selectedCarIndex) {
        case PLAYER_CAR_RED:
            // Use frame 36 for display
            if (game->playerRedFrames[36]) {
                carTexture = game->playerRedFrames[36];
            } else if (game->playerRedFrames[0]) {
                carTexture = game->playerRedFrames[0];
            }
            carName = "RED MUSCLE CAR";
            carNameColor = (SDL_Color){255, 100, 100, 255}; // Red color
            powerDescription = "POWER: DOUBLE POINTS (2x score)";
            powerDescColor = (SDL_Color){255, 100, 100, 255};
            break;
        case PLAYER_CAR_BLUE:
            // Load blue car frames if not already loaded
            if (!game->playerBlueFrames[0]) {
                loadPlayerCarFrames(game, PLAYER_CAR_BLUE);
            }

            if (game->playerBlueFrames[36]) {
                carTexture = game->playerBlueFrames[36];
            } else if (game->playerBlueFrames[0]) {
                carTexture = game->playerBlueFrames[0];
            }
            carName = "BLUE MUSCLE CAR";
            carNameColor = (SDL_Color){100, 150, 255, 255}; // Blue color
            powerDescription = "POWER: SLOW MOTION (30% speed)";
            powerDescColor = (SDL_Color){100, 150, 255, 255};
            break;
        case PLAYER_CAR_BLACK_SPORT:
            // Load black sport car frames if not already loaded
            if (!game->playerBlackSportFrames[0]) {
                loadPlayerCarFrames(game, PLAYER_CAR_BLACK_SPORT);
            }

            if (game->playerBlackSportFrames[36]) {
                carTexture = game->playerBlackSportFrames[36];
            } else if (game->playerBlackSportFrames[0]) {
                carTexture = game->playerBlackSportFrames[0];
            }
            carName = "BLACK SPORT CAR";
            carNameColor = silver; // Silver color for black sport car
            powerDescription = "POWER: PHANTOM MODE (pass through)";
            powerDescColor = silver;
            break;
    }

    if (carTexture) {
        // Calculate scale for display
        float displayScale = 2.0f;
        int displayWidth, displayHeight;
        SDL_QueryTexture(carTexture, NULL, NULL, &displayWidth, &displayHeight);
        displayWidth = (int)(displayWidth * displayScale);
        displayHeight = (int)(displayHeight * displayScale);

        // Apply selection animation
        float pulse = sin(game->carSelectTimer * 5.0f) * 0.1f + 1.0f;
        if (game->carSelectConfirmed) {
            pulse = 1.0f; // Stop pulsing when confirmed
        }

        int finalWidth = (int)(displayWidth * pulse);
        int finalHeight = (int)(displayHeight * pulse);

        SDL_Rect carRect = {
            SCREEN_WIDTH/2 - finalWidth/2,
            carDisplayY - finalHeight/2,
            finalWidth,
            finalHeight
        };

        SDL_RenderCopy(game->renderer, carTexture, NULL, &carRect);
    }

    // Car name with appropriate color
    renderText(game, carName, SCREEN_WIDTH/2, carDisplayY + 120, game->font, carNameColor, true);

    // Power description
    renderText(game, powerDescription, SCREEN_WIDTH/2, carDisplayY + 160, game->smallFont, powerDescColor, true);
    renderText(game, "ALL POWERS: 3s DURATION, 30s COOLDOWN", SCREEN_WIDTH/2, carDisplayY + 190, game->smallFont, cyan, true);

    // Car selection indicator
    char selectionText[32];
    sprintf(selectionText, "%d / %d", game->selectedCarIndex + 1, NUM_PLAYER_CARS);
    renderText(game, selectionText, SCREEN_WIDTH/2, carDisplayY + 220, game->smallFont, cyan, true);

    // Instructions
    if (!game->carSelectConfirmed) {
        renderText(game, "USE LEFT/RIGHT ARROWS TO CHOOSE", SCREEN_WIDTH/2, carDisplayY + 260, game->font, cyan, true);
        renderText(game, "PRESS SPACE TO CONFIRM", SCREEN_WIDTH/2, carDisplayY + 300, game->font, cyan, true);
    } else {
        // Confirmation message
        float flash = fmod(game->carSelectTimer, 0.5f) > 0.25f ? 1.0f : 0.5f;
        SDL_Color confirmColor = {100, 255, 100, (Uint8)(255 * flash)};
        renderText(game, "STARTING GAME...", SCREEN_WIDTH/2, carDisplayY + 260, game->font, confirmColor, true);
    }

    renderText(game, "PRESS ESC TO GO BACK", SCREEN_WIDTH/2, SCREEN_HEIGHT - 50, game->smallFont, white, true);

    renderParticles(game);
    SDL_RenderPresent(game->renderer);
}

void renderStartAnimation(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 40, 40, 50, 255);
    SDL_RenderClear(game->renderer);
    SDL_SetRenderDrawColor(game->renderer, 50, 50, 60, 255);
    SDL_Rect road = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &road);
    SDL_SetRenderDrawColor(game->renderer, 200, 200, 100, 255);
    for (int i = 1; i < NUM_LANES; i++) {
        int x = i * LANE_WIDTH;
        for (int y = ((int)game->roadOffset % 80) - 80; y < SCREEN_HEIGHT; y += 80) {
            SDL_Rect line = {x - 2, y, 4, 40};
            SDL_RenderFillRect(game->renderer, &line);
        }
    }

    // Render police car if still active
    if (game->showStartPolice) {
        SDL_Rect policeRect = {
            (int)(game->startPoliceCar.x - game->startPoliceCar.width/2),
            (int)(game->startPoliceCar.y - game->startPoliceCar.height/2),
            game->startPoliceCar.width,
            game->startPoliceCar.height
        };
        SDL_RenderCopy(game->renderer, game->carTextures[ENTITY_CAR_POLICE], NULL, &policeRect);
    }

    int countdown = 3 - (int)game->animationTimer;
    if (countdown > 0) {
        char countText[2]; sprintf(countText, "%d", countdown);
        SDL_Color yellow = {255, 255, 0, (Uint8)(255 * (1.0f - fmod(game->animationTimer, 1.0f)))};
        renderText(game, countText, SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 100, game->titleFont, yellow, true);
    } else {
        SDL_Color green = {0, 255, 0, 255};
        renderText(game, "GO!", SCREEN_WIDTH/2, SCREEN_HEIGHT/2 - 100, game->titleFont, green, true);
    }

    // Apply shake effect
    float shakeX = 0.0f, shakeY = 0.0f;
    if (game->shakeTimer > 0.0f) {
        shakeX = ((rand() % 100 - 50) / 50.0f) * game->shakeIntensity;
        shakeY = ((rand() % 100 - 50) / 50.0f) * game->shakeIntensity;
    }

    SDL_Rect playerRect = { (int)(game->player.x - game->player.width/2 + shakeX), (int)(game->player.y - game->player.height/2 + shakeY), game->player.width, game->player.height };
    SDL_RenderCopy(game->renderer, game->playerTexture, NULL, &playerRect);
    renderParticles(game);
    SDL_RenderPresent(game->renderer);
}

void drawLinearSpeedometer(Game* game, int x, int y) {
    int width = 250;
    int height = 60;

    // === USE SMOOTHED SPEED ===
    float speed = game->displaySpeed;
    // ==========================

    SDL_Rect bg = {x, y, width, height};
    SDL_SetRenderDrawColor(game->renderer, 20, 20, 20, 255);
    SDL_RenderFillRect(game->renderer, &bg);
    SDL_SetRenderDrawColor(game->renderer, 150, 150, 150, 255);
    SDL_RenderDrawRect(game->renderer, &bg);

    SDL_RenderSetClipRect(game->renderer, &bg);

    float pixelScale = 4.0f;
    int center = x + width / 2;
    int minVal = (int)(speed - (width / 2) / pixelScale);
    int maxVal = (int)(speed + (width / 2) / pixelScale);
    int startTick = (minVal / 10) * 10;

    for (int v = startTick; v <= maxVal; v += 10) {
        int drawX = center + (int)((v - speed) * pixelScale);

        if (v % 20 == 0) {
            SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
            SDL_RenderDrawLine(game->renderer, drawX, y + 10, drawX, y + 25);
            char numStr[16]; sprintf(numStr, "%d", v);
            if (game->smallFont) renderText(game, numStr, drawX, y + 40, game->smallFont, (SDL_Color){255, 255, 255, 255}, true);
        } else {
            SDL_SetRenderDrawColor(game->renderer, 150, 150, 150, 255);
            SDL_RenderDrawLine(game->renderer, drawX, y + 15, drawX, y + 25);
        }
    }
    SDL_RenderSetClipRect(game->renderer, NULL);
    SDL_SetRenderDrawColor(game->renderer, 255, 50, 50, 255);
    SDL_Rect redLine = {center - 1, y, 3, height};
    SDL_RenderFillRect(game->renderer, &redLine);
}

void renderGame(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 40, 40, 50, 255);
    SDL_RenderClear(game->renderer);

    // NEW: Render road environment
    renderRoadEnvironment(game);

    // NEW: Render road transition effects
    renderRoadTransition(game);

    // NEW: Draw environment indicator
    SDL_Color envColor;
    const char* envName = "";

    switch(game->currentRoad) {
        case ROAD_NORMAL:
            envColor = (SDL_Color){100, 255, 100, 255};
            envName = "CITY HIGHWAY";
            break;
        case ROAD_SNOWY:
            envColor = (SDL_Color){200, 230, 255, 255};
            envName = "SNOWY ROAD";
            break;
        case ROAD_DESERT:
            envColor = (SDL_Color){255, 215, 0, 255};
            envName = "DESERT ROAD";
            break;
    }

    // Show environment name during transitions
    if (game->roadTransitioning) {
        float pulse = sin(SDL_GetTicks() * 0.005f) * 0.5f + 0.5f;
        envColor.a = (Uint8)(255 * pulse);
        renderText(game, envName, SCREEN_WIDTH/2, SCREEN_HEIGHT - 100, game->titleFont, envColor, true);
    }

    // Show road change timer
    if (game->roadChangeTimer < 10.0f) {
        char timerText[32];
        sprintf(timerText, "ROAD CHANGE IN: %.1fs", game->roadChangeTimer);
        SDL_Color timerColor = {255, 255, 100, 255};
        renderText(game, timerText, SCREEN_WIDTH/2, SCREEN_HEIGHT - 50, game->font, timerColor, true);
    }

    // Render all entities
    for (int i = 0; i < game->numEntities; i++) {
        Entity* e = &game->entities[i];
        if (!e->active) continue;
        SDL_Rect destRect = { (int)(e->x - e->width/2), (int)(e->y - e->height/2), e->width, e->height };
        if (e->type == ENTITY_BARRIER) SDL_RenderCopy(game->renderer, game->barrierTexture, NULL, &destRect);
        else if (game->carTextures[e->type]) SDL_RenderCopy(game->renderer, game->carTextures[e->type], NULL, &destRect);
    }

    float tilt = sin(SDL_GetTicks() * 0.01f) * 2.0f;
    float shakeX = 0.0f, shakeY = 0.0f;
    if (game->shakeTimer > 0.0f) {
        shakeX = ((rand() % 100 - 50) / 50.0f) * game->shakeIntensity;
        shakeY = ((rand() % 100 - 50) / 50.0f) * game->shakeIntensity;
    }

    SDL_Rect playerRect = {
        (int)(game->player.x - game->player.width/2 + tilt + shakeX),
        (int)(game->player.y - game->player.height/2 + shakeY),
        game->player.width,
        game->player.height
    };

    // MODIFIED: Apply phantom mode transparency
    if (game->player.activePower == POWER_PHANTOM && game->player.powerActive) {
        // Flash effect: alternate between transparent and normal
        bool flashOn = (game->player.phantomFlashCounter / 5) % 2 == 0;
        if (flashOn) {
            SDL_SetTextureAlphaMod(game->playerTexture, 128); // Semi-transparent
        } else {
            SDL_SetTextureAlphaMod(game->playerTexture, 255); // Normal
        }
    } else {
        SDL_SetTextureAlphaMod(game->playerTexture, 255); // Ensure normal alpha
    }

    SDL_RenderCopy(game->renderer, game->playerTexture, NULL, &playerRect);

    // Reset alpha modulation after rendering
    SDL_SetTextureAlphaMod(game->playerTexture, 255);

    SDL_Color neonBlue = {100, 200, 255, 255};
    char scoreText[64]; sprintf(scoreText, "SCORE: %d", game->score);
    renderText(game, scoreText, 20, 20, game->scoreFont, neonBlue, false);

    // Timer display
    int minutes = (int)(game->gameTimer / 60);
    int seconds = (int)(game->gameTimer) % 60;
    int milliseconds = (int)((game->gameTimer - (int)game->gameTimer) * 100);
    char timerText[32];
    sprintf(timerText, "%02d:%02d.%02d", minutes, seconds, milliseconds);
    SDL_Color timerColor = {255, 255, 100, 255};
    renderText(game, timerText, SCREEN_WIDTH/2, 20, game->scoreFont, timerColor, true);

    // NEW SPEEDOMETER
    drawLinearSpeedometer(game, SCREEN_WIDTH - 270, 20);

    // NEW: Render power UI (without overlapping text)
    renderPowerUI(game);

    renderParticles(game);
    SDL_RenderPresent(game->renderer);
}

void renderGameOver(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, 30, 20, 20, 255);
    SDL_RenderClear(game->renderer);
    float pulse = sin(SDL_GetTicks() * 0.005f) * 0.5f + 0.5f;
    SDL_SetRenderDrawColor(game->renderer, (Uint8)(60 + 20 * pulse), (Uint8)(30 + 10 * pulse), (Uint8)(30 + 10 * pulse), 255);
    SDL_Rect bg = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(game->renderer, &bg);
    SDL_Color red = {255, 100, 100, 255}, white = {255, 255, 255, 255}, yellow = {255, 220, 0, 255}, cyan = {100, 255, 255, 255};
    renderText(game, "GAME OVER", SCREEN_WIDTH/2, 150, game->titleFont, red, true);
    char scoreText[64]; sprintf(scoreText, "SCORE: %d", game->score);
    renderText(game, scoreText, SCREEN_WIDTH/2, 300, game->scoreFont, white, true);
    if (game->score == game->bestScore) renderText(game, "NEW HIGH SCORE!", SCREEN_WIDTH/2, 380, game->font, yellow, true);
    else { char bestText[64]; sprintf(bestText, "BEST: %d", game->bestScore); renderText(game, bestText, SCREEN_WIDTH/2, 380, game->font, yellow, true); }
    renderText(game, "PRESS SPACE TO CONTINUE", SCREEN_WIDTH/2, 550, game->font, cyan, true);
    renderParticles(game);
    SDL_RenderPresent(game->renderer);
}

int main(int argc, char* argv[]) {
    printf("=== HIGHWAY RUSH STARTING ===\n");
    srand((unsigned int)time(NULL));
    Game game = {0};
    game.state = STATE_MENU;
    game.bestScore = 0;
    game.menuFade = 0;
    game.fading = false;
    game.animationTimer = 0;
    if (!initSDL(&game)) { printf("Failed to initialize!\n"); return 1; }

    // NOTE: Music is NOT played here anymore. It starts in updateGame after splash screen.

    bool running = true;
    Uint32 lastTime = SDL_GetTicks();
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;
        handleEvents(&game, &running);
        updateGame(&game, deltaTime);
        if (game.state == STATE_SPLASH) renderSplash(&game); // NEW
        else if (game.state == STATE_MENU) renderMenu(&game);
        else if (game.state == STATE_CAR_SELECT) renderCarSelect(&game); // NEW: Car selection screen
        else if (game.state == STATE_START_ANIMATION) renderStartAnimation(&game);
        else if (game.state == STATE_PLAYING) renderGame(&game);
        else if (game.state == STATE_GAMEOVER) renderGameOver(&game);
        SDL_Delay(1);
    }
    closeSDL(&game);
    return 0;
}