#pragma once

#include "tilemap/tilemap.h"

typedef struct TileMapCollisionObject
{
    Rectangle hitbox;
    Vector2 position;
    Vector2 velocity;
    bool grounded;
} TileMapCollisionObject;

void moveAndCollideXY(const Layer *layer, TileMap *tileMap, TileMapCollisionObject *object, float deltaTime);

Layer* getCollisionLayer(TileMap *tileMap);
