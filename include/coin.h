#pragma once

#include <raylib.h>

#define NUM_OF_COINS (10)
#define COIN_RADIUS (10.0F)

typedef struct Coin
{
    Vector2 position;
    bool active;
} Coin;

void initCoinPool(Coin *coinPool);
Coin *acquireCoin(Coin *coinPool);
void releaseCoin(Coin *coin);
void handleCoins(Coin *coinPool);
void drawCoins(Coin *coinPool);
