#include "coin.h"
#include "states.h"
#include "states/gamestate.h"

#include <math.h>

#include <raymath.h>

#include "tilemap/tilemap_collision.h"
#include "tilemap/tilemap_loader.h"
#include "tilemap/tilemap_renderer.h"

static bool finishState = false;

static GameState gameState = 
{
        .tilemap = {0},
        .player = {0},
        .coinPool = {0},
        .coins = 0
};

static Camera2D camera = {0};

void initializeGameState(void)
{
    finishState = false;

    camera.offset = (Vector2){ (float) GetScreenWidth() / 2.0f, (float) GetScreenHeight() /2.0f };
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    gameState.coins = 0;

    initCoinPool(gameState.coinPool);

    initTileMap(&gameState.tilemap, ASSETS_PATH"tilemap.json");

    initPlayer(&gameState.player);
}

void unloadGameState(void)
{
    cleanUpTileMap(&gameState.tilemap);
    cleanUpPlayer(&gameState.player);
}

bool finishGameState(void)
{
    return finishState;
}

void incrementCoin(void)
{
    gameState.coins++;
}

static void handleCoinCollection(Player *player, Coin *coinPool)
{
    for (int i = 0; i < NUM_OF_COINS; i++)
    {
        if (coinPool[i].active)
        {
            TileMapCollisionObject *collisionObject = &player->collisionObject;

            if (CheckCollisionCircleRec(coinPool[i].position, COIN_RADIUS, collisionObject->hitbox))
            {
                releaseCoin(&coinPool[i]);
                incrementCoin();
            }
        }
    }
}

static void updateCamera(const float deltaTime)
{
    TileMapCollisionObject *collisionObject = &gameState.player.collisionObject;

    Vector2 playerOffset = (Vector2) {
            .x = collisionObject->position.x + (collisionObject->hitbox.width / 2.0f),
            .y = collisionObject->position.y + (collisionObject->hitbox.height / 2.0f)
    };

    camera.target = Vector2Lerp(camera.target, playerOffset, 10.0f * deltaTime);

    camera.zoom = expf(logf(camera.zoom) + ((float)GetMouseWheelMove()*0.1f));
    camera.zoom = Clamp(camera.zoom, 0.75f, 1.5f);
}

static void handleCollisions(const float deltaTime)
{
    Layer *layer = getCollisionLayer(&gameState.tilemap);
    if (!layer) return;
    
    moveAndCollideXY(layer, &gameState.tilemap, (TileMapCollisionObject*) &gameState.player, deltaTime);
}

void updateGameState(const float deltaTime)
{
    handlePlayer(deltaTime, &gameState.player);

    handleCollisions(deltaTime);

    handleCoinCollection(&gameState.player, gameState.coinPool);

    updateCamera(deltaTime);
}

void drawGameState(const float deltaTime)
{
    BeginMode2D(camera);
        drawTileMap(&gameState.tilemap, &camera);
        drawPlayer(&gameState.player);
    EndMode2D();

    if (deltaTime != 0)
    {
        Vector2 currentPos = Vector2Zero();
        const int FONT_SIZE = 20;

        DrawText (
            TextFormat("CURRENT FPS: %i", (int) (1.0f/deltaTime)),  
            currentPos.x, 
            currentPos.y, 
            FONT_SIZE, 
            GREEN
        );

        currentPos.y += 50;

        TileMapCollisionObject *collisionObject = &gameState.player.collisionObject;

        DrawText (
            TextFormat("ACCELERATION Y M/2^2: %i", (int) (collisionObject->velocity.y * deltaTime - 0 / deltaTime)), 
            currentPos.x, 
            currentPos.y, 
            FONT_SIZE, 
            GREEN
        );

        currentPos.y += 50;

        DrawText(
            TextFormat("ACCELERATION X M/2^2: %i", (int) (collisionObject->velocity.x * deltaTime - 0 / deltaTime)), 
            currentPos.x, 
            currentPos.y, 
            FONT_SIZE, 
            GREEN
        );

        currentPos.y += 50;

        DrawText(
            TextFormat("COINS: %i", gameState.coins), 
            currentPos.x, 
            currentPos.y, 
            FONT_SIZE, 
            GREEN
        );
    }
}
