#include "coin.h"

#include <stdlib.h>

#include "constants.h"
#include "math.h"

static void initCoin(Coin *coin)
{
    coin->position = (Vector2) {
        .x = 0,
        .y = 0
    };
}

void initCoinPool(Coin *coinPool)
{
    for (int i = 0; i < NUM_OF_COINS; i++)
    {
        coinPool[i].active = false;
        initCoin(&coinPool[i]);
    }
}

Coin *acquireCoin(Coin *coinPool)
{
    for (int i = 0; i < NUM_OF_COINS; i++)
    {
        if (!coinPool[i].active)
        {
            coinPool[i].active = true;
            return &coinPool[i];
        }
    }
    return NULL;
}

void releaseCoin(Coin *coin)
{
    if (coin != NULL)
    {
        coin->active = false;
    }
}

#define COIN_HOVER_FREQUENCY (0.5f)
#define COIN_HOVER_AMPLITUDE (0.5F)

static void handleHover(Coin *coin)
{
   coin->position.y += (float) sin(GetTime() * M_PI * 2 * COIN_HOVER_FREQUENCY) * COIN_HOVER_AMPLITUDE;
}

void handleCoins(Coin *coinPool)
{
    for (int i = 0; i < NUM_OF_COINS; i++)
    {
        if (coinPool[i].active)
        {
            handleHover(&coinPool[i]);
        }
    }
}

static void drawCoin(Coin *coin)
{
    DrawCircleV(coin->position, COIN_RADIUS, YELLOW);
}

void drawCoins(Coin *coinPool)
{
    for (int i = 0; i < NUM_OF_COINS; i++)
    {
        if (coinPool[i].active)
        {
            drawCoin(&coinPool[i]);
        }
    }
}