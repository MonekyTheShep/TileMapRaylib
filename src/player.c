#include "player.h"

#include <math.h>

#include <raymath.h>

#include "constants.h"

static void initSpriteSheet(SpriteSheetData *spriteSheet, Texture texture, int numOfFrames)
{
    spriteSheet->spritesheet = texture;
    spriteSheet->numOfFrames = numOfFrames;
    spriteSheet->frameWidth =
            ((float) spriteSheet->spritesheet.width
             / (float) spriteSheet->numOfFrames);
}

static void initPlayerAnimation(Player *player, SpriteSheetData *defaultSpriteSheet)
{
    player->dir = RIGHT;
    player->animationState = IDLE;

    player->currentSpriteSheet = defaultSpriteSheet;

    player->animation.frameRec = (Rectangle) 
    {
        .x = 0.0f,
        .y = 0.0f,
        .width = (float) defaultSpriteSheet->frameWidth,
        .height = (float) defaultSpriteSheet->spritesheet.height
    };
    
    player->animation.frameSpeed = 8;
    player->animation.currentFrame = 0;
    player->animation.frameCounter = 0;
}   

void initPlayer(Player *player)
{
    TileMapCollisionObject *collisionObject = &player->collisionObject;

    collisionObject->velocity = Vector2Zero();

    collisionObject->position = (Vector2) 
    {
        .x = 50.0f,
        .y = 100.0f
    };

    collisionObject->grounded = false;
    player->hasDoubleJump = false;

    SpriteSheetData *runSpriteSheet = &player->spritesheets[PLAYER_RUN_ANIMATION];

    initSpriteSheet (
        runSpriteSheet,
        LoadTexture(ASSETS_PATH"scarfy.png"),
        6
    );

    initPlayerAnimation (
        player, 
        runSpriteSheet
    );

    collisionObject->hitbox = (Rectangle) {
        .x = collisionObject->position.x,
        .y = collisionObject->position.y,
        .width = player->animation.frameRec.width,
        .height = player->animation.frameRec.height
    };
}

void cleanUpPlayer(Player *player)
{
    for (int i = 0; i < NUM_OF_PLAYER_ANIMATION; i++)
    {
        UnloadTexture(player->spritesheets[i].spritesheet);
    }
}

static void switchSpriteSheet(Player *player, PlayerAnimationState changeState)
{
    switch (changeState)
    {
        case RUNNING:
            player->currentSpriteSheet = &player->spritesheets[PLAYER_RUN_ANIMATION];
        default:
            break;
    }
}

static void resetAnimation(Player *player)
{
    player->animation.frameRec.x = 0;
    player->animation.frameRec.y = 0;
    player->animation.currentFrame = 0;
    player->animation.frameCounter = 0;
}

static void changeAnimation(Player *player, PlayerAnimationState changeState)
{
    if (player->animationState != changeState)
    {
        resetAnimation(player);
        switchSpriteSheet(player, changeState);
        player->animationState = changeState;
    }
}

static void playAnimation(Player *player)
{
    player->animation.frameCounter++;
    if (player->animation.frameCounter >= (60 / player->animation.frameSpeed))
    {
        player->animation.frameCounter = 0;

        player->animation.currentFrame++;
        player->animation.currentFrame %= player->currentSpriteSheet->numOfFrames;

        player->animation.frameRec.x = (float) player->animation.currentFrame * player->currentSpriteSheet->frameWidth;
    }
}

static void handleAnimation(Player *player)
{
    switch (player->animationState)
    {
        case IDLE:
            break;
        case RUNNING:
            playAnimation(player);
            break;
    }
}

static void handleInput(Player *player, const float deltaTime)
{
    const float playerSpeed = IsKeyDown(KEY_LEFT_SHIFT)
            ? PLAYER_SPEED * PLAYER_SPEED_MULTIPLIER
            : PLAYER_SPEED;

    TileMapCollisionObject *collisionObject = &player->collisionObject;

    if (IsKeyDown(KEY_A))
    {
        changeAnimation(player, RUNNING);
        collisionObject->velocity.x -= playerSpeed * deltaTime;
        player->dir = LEFT;
    }
    else if (IsKeyDown(KEY_D))
    {
        changeAnimation(player, RUNNING);
        collisionObject->velocity.x += playerSpeed * deltaTime;
        player->dir = RIGHT;
    }
    else changeAnimation(player, IDLE);

    if (IsKeyPressed(KEY_SPACE) && !collisionObject->grounded)
    {
        if (player->hasDoubleJump)
        {
            collisionObject->velocity.y = PLAYER_JUMP_VELOCITY;
            player->hasDoubleJump = false;
        }
    }

    if (IsKeyDown(KEY_SPACE) && collisionObject->grounded)
    {
        collisionObject->velocity.y = PLAYER_JUMP_VELOCITY;
        collisionObject->grounded = false;
        player->hasDoubleJump = true;
    }
}

static void applyGravity(Player *player, const float deltaTime)
{
    TileMapCollisionObject *collisionObject = &player->collisionObject;

    collisionObject->velocity.y += GRAVITY_VELOCITY * deltaTime;
}

static void applyFriction(Player *player, const float deltaTime)
{
    TileMapCollisionObject *collisionObject = &player->collisionObject;

    collisionObject->velocity.x -= collisionObject->velocity.x * PLAYER_FRICTION * deltaTime;

    if (fabsf(collisionObject->velocity.x) < PLAYER_STOP_SPEED * deltaTime)
        collisionObject->velocity.x = 0.0f;

    // collisionObject->velocity.x *= powf(1.0f - FRICTION, deltaTime);
}

static void handlePlayerOrientation(Player *player)
{
    if (player->dir == LEFT)
    {
        if (player->animation.frameRec.width > 0.0f)
            player->animation.frameRec.width *= -1;
    }
    else if (player->dir == RIGHT)
    {
        if (player->animation.frameRec.width < 0.0f)
            player->animation.frameRec.width *= -1;
    }
}

void handlePlayer(const float deltaTime, Player *player)
{
    handleInput(player, deltaTime);

    applyGravity(player, deltaTime);

    applyFriction(player, deltaTime);

    handleAnimation(player);

    handlePlayerOrientation(player);
}

void drawPlayer(Player *player)
{
    TileMapCollisionObject *collisionObject = &player->collisionObject;
    
    // DrawRectangleRec(player->hitbox, Fade(RED, 0.5f));
    DrawTextureRec(player->currentSpriteSheet->spritesheet, player->animation.frameRec, collisionObject->position, WHITE);
}
