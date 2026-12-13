#include "tilemap/tilemap_collision.h"

#include <string.h>

#include <raylib.h>

static void resolveCollisionX(const Layer *layer, TileMap *tileMap, TileMapCollisionObject *object)
{
    for (int i = 0; i < tileMap->height; i++)
    {
        for (int j = 0; j < tileMap->width; j++)
        {
            if (!layer->data[i * tileMap->width + j]) continue;

            const Rectangle tileHitbox = {
                    .x = (float) (j * tileMap->tileWidth),
                    .y = (float) (i * tileMap->tileHeight),
                    .height = (float) tileMap->tileHeight,
                    .width = (float) tileMap->tileWidth
            };

            Rectangle tempHitBox = {
                    .x = object->position.x,
                    .y = object->position.y,
                    .width = object->hitbox.width,
                    .height = object->hitbox.height
            };

            if (CheckCollisionRecs(tempHitBox, tileHitbox))
            {
                const bool movingRight = object->velocity.x > 0.0f;
                const bool movingLeft = object->velocity.x < 0.0f;

                if (movingRight)
                {
                    object->position.x = tileHitbox.x - object->hitbox.width;
                }
                else if (movingLeft) 
                {
                    object->position.x = tileHitbox.x + tileHitbox.width;
                }

                object->velocity.x = 0.0f;
            }
        }
    }
}

static void resolveCollisionY(const Layer *layer, TileMap *tileMap, TileMapCollisionObject *object)
{
    for (int i = 0; i < tileMap->height; i++)
    {
        for (int j = 0; j < tileMap->width; j++)
        {
            if (!layer->data[i * tileMap->width + j]) continue;

            const Rectangle tileHitbox = {
                    .x = (float) (j * tileMap->tileWidth),
                    .y = (float) (i * tileMap->tileHeight),
                    .height = (float) tileMap->tileHeight,
                    .width = (float) tileMap->tileWidth
            };

            Rectangle tempHitBox = {
                    .x = object->position.x,
                    .y = object->position.y,
                    .width = object->hitbox.width,
                    .height = object->hitbox.height
            };

            if (CheckCollisionRecs(tempHitBox, tileHitbox))
            {
                const bool movingDownwards = object->velocity.y > 0.0f;
                const bool movingUpwards = object->velocity.y < 0.0f;

                if (movingDownwards) 
                {
                    object->position.y = tileHitbox.y - object->hitbox.height;
                    object->grounded = true;
                }
                else if (movingUpwards) 
                {
                    object->position.y = tileHitbox.y + tileHitbox.height;
                }

                object->velocity.y = 0.0f;
            }
        }
    }
}

void moveAndCollideXY(const Layer *layer, TileMap *tileMap, TileMapCollisionObject *object, const float deltaTime)
{
    object->position.x += object->velocity.x * deltaTime;
    resolveCollisionX(layer, tileMap, object);
    object->hitbox.x = object->position.x;

    object->position.y += object->velocity.y * deltaTime;
    resolveCollisionY(layer, tileMap, object);
    object->hitbox.y = object->position.y;
}

Layer* getCollisionLayer(TileMap *tileMap)
{
    static Layer* collision = NULL;

    if (!collision) 
    {
        for (int i = 0; i < tileMap->numOfLayers; i++)
        {
            if (strcmp(tileMap->layers[i].name, "collision") == 0)
            {
                collision = &tileMap->layers[i];
            }
        }
    }

    return collision;
}
