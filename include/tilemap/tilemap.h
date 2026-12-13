#pragma once

#include <stdlib.h>

#include <raylib.h>

typedef struct Chunk
{
    unsigned int *data;
    int width;
    int height;
    int x;
    int y;
} Chunk;

typedef struct Layer
{
    Texture img;
    Chunk *chunks;
    struct Layer *layers;
    char *name;
    char *image;
    char *type;
    char *tintColor;
    unsigned int *data;
    double offsetX;
    double offsetY;
    int width;
    int height;
    int imageHeight;
    int imageWidth;
    int numOfLayers;
    bool repeatX;
    bool repeatY;
    bool visible;
} Layer;

typedef struct TileSet
{
    Texture tileset;
    char *image;
    int imageWidth;
    int imageHeight;

    int spacing;
    int margin;

    int columns;

    unsigned int firstGid;

    int tileCount;
    int tileWidth;
    int tileHeight;
} TileSet;

enum TileMapRenderOrder
{
    RIGHT_UP,
    RIGHT_DOWN,
    LEFT_UP,
    LEFT_DOWN
};

typedef struct TileMap
{
    Layer *layers;
    Layer *collision;
    TileSet *tilesets;
    char *renderOrder;

    int tileWidth;
    int tileHeight;

    int width;
    int height;

    int numOfLayers;
    int numOfTilesets;

    bool infinite;
} TileMap;

