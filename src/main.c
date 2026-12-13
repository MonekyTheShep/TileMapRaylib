#include <raylib.h>

#define RAYGUI_IMPLEMENTATION
#include <raygui.h>

#include "states.h"

#define SCREEN_WIDTH (800)
#define SCREEN_HEIGHT (600)
#define SCREEN_TITLE ("Tilemap")

//----------------------------------------------------------------------------------
// Main Module Variables
//----------------------------------------------------------------------------------
States menuState = TITLE_STATE;

//----------------------------------------------------------------------------------
// Function Prototypes
//----------------------------------------------------------------------------------
static void changeState(States changeState);
static void updateDrawFrame(void);
static void unloadCurrentState(void);

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_TITLE);
    SetTargetFPS(60);

    initializeTitleState();

    while (!WindowShouldClose())
    {
        if (menuState == EXIT)
        {
            break;
        }

        updateDrawFrame();
    }
    
    unloadCurrentState();

    CloseWindow();
    return 0;
}


//----------------------------------------------------------------------------------
// Function Implementation
//----------------------------------------------------------------------------------
static void unloadCurrentState(void)
{
    // Unload Current State before closing window.
    switch (menuState)
    {
        case TITLE_STATE:
            unloadTitleState();
        case GAME_STATE:
            unloadGameState();
            break;
        default:
            break;
    }
}

static void changeState(States changeState)
{
    unloadCurrentState();
    
    switch (changeState)
    {
        case TITLE_STATE:
            initializeTitleState();
            break;
        case GAME_STATE:
            initializeGameState();
            break;
        default:
            break;
    }

    menuState = changeState;
}

static void updateDrawFrame(void)
{
    const float deltaTime = GetFrameTime();

    // Update logic for each state
    switch (menuState)
    {
        case TITLE_STATE:
            updateTitleState();
            if (finishTitleState()) changeState(GAME_STATE);
            if (exitState()) changeState(EXIT);
            break;
        case GAME_STATE:
            updateGameState(deltaTime);
            if (finishGameState()) changeState(TITLE_STATE);
            break;
        default:
            break;
    }

    // Draw for each state
    BeginDrawing();
    ClearBackground(WHITE);
    switch (menuState)
    {
        case TITLE_STATE:
            drawTitleState();
            break;
        case GAME_STATE:
            drawGameState(deltaTime);
            break;
        default: break;
    }
    EndDrawing();
}
