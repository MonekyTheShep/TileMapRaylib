#pragma once

#include "tilemap/tilemap.h"
#include "player.h"
#include "coin.h"
#include "constants.h"

typedef struct GameState
{
    TileMap tilemap;
    Player player;
    Coin coinPool[NUM_OF_COINS];
    int coins;
} GameState;

void incrementCoin(void);
