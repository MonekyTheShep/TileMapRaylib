#pragma once

#include <raylib.h>

#include "tilemap/tilemap_collision.h"


typedef struct PlayerAnimation
{
    Rectangle frameRec;
    int frameSpeed;
    int currentFrame;
    int frameCounter;
} PlayerAnimation;

typedef struct SpriteSheetData
{
    Texture spritesheet;
    float frameWidth;
    int numOfFrames;
} SpriteSheetData;

typedef enum PlayerAnimationState
{
    IDLE,
    RUNNING
} PlayerAnimationState;

typedef enum PlayerDir
{
    LEFT,
    RIGHT
} PlayerDir;


enum PlayerAnimationIndex 
{
    PLAYER_RUN_ANIMATION = 0,
    NUM_OF_PLAYER_ANIMATION
};

#define PLAYER_SPEED (6000.0f)
#define PLAYER_STOP_SPEED (PLAYER_SPEED / 2.0F)
#define PLAYER_FRICTION (12.0f)
#define PLAYER_SPEED_MULTIPLIER (1.5f)
#define PLAYER_JUMP_VELOCITY (-750.0f)

typedef struct Player
{
    TileMapCollisionObject collisionObject;
    PlayerAnimation animation;
    SpriteSheetData spritesheets[NUM_OF_PLAYER_ANIMATION];
    SpriteSheetData *currentSpriteSheet;
    PlayerDir dir;
    PlayerAnimationState animationState;
    bool hasDoubleJump;
} Player;

void initPlayer(Player *player);

void cleanUpPlayer(Player *player);

void handlePlayer(float deltaTime, Player *player);

void drawPlayer(Player *player);
