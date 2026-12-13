#include "tilemap/tilemap_renderer.h"
#include "tilemap/tilemap.h"

#include <raylib.h>
#include <stdio.h>
#include <string.h>

#include <raymath.h>

static TileSet *getTileSet(TileMap *tileMap, const unsigned int gid)
{
    for (int i = tileMap->numOfTilesets - 1; i >= 0; i--)
    {
        if (tileMap->tilesets[i].firstGid <= gid)
            return &tileMap->tilesets[i];
    }

    return NULL;
}

#define DEFAULT_COLOR (Color) { .r = 255, .g = 255, .b = 255, .a = (int) (opacity * 255)}

static Color hexToRGB(const char *hex, float opacity)
{
    const bool invalidHex = (hex == NULL) || (strlen(hex) != 7) || (hex[0] != '#');
    if (invalidHex) return DEFAULT_COLOR;

    char hexSub[7];
    strncpy(hexSub, hex + 1, 6);
    hexSub[6] = '\0';

    char *endPtr;
    int num = (int)strtol(hexSub, &endPtr, 16);

    if (endPtr != hexSub + 6) return DEFAULT_COLOR;

    return (Color)
    {
        .r = num >> 16 & 0XFF,
        .g = num >> 8 & 0XFF,
        .b = num & 0XFF,
        .a = (int) (opacity * 255)
    };
}


#define FLIPPED_HORIZONTALLY_FLAG (0x80000000)
#define FLIPPED_VERTICALLY_FLAG (0x40000000)
#define FLIPPED_DIAGONALLY_FLAG (0x20000000)
#define ROTATED_HEXAGONAL_120_FLAG (0x10000000)
#define ALL_FLAGS (FLIPPED_HORIZONTALLY_FLAG | FLIPPED_VERTICALLY_FLAG | FLIPPED_DIAGONALLY_FLAG | ROTATED_HEXAGONAL_120_FLAG)

typedef struct TileFlags
{
    bool flippedHorizontally;
    bool flippedVertically;
    bool flippedDiagonally;
    bool rotatedHex120;
} TileFlags;

static void evalFlippedFlags(unsigned int *gid, TileFlags *tileFlags)
{
    if (!(*gid & ALL_FLAGS)) return;

    tileFlags->flippedHorizontally = (*gid & FLIPPED_HORIZONTALLY_FLAG);
    tileFlags->flippedVertically = (*gid & FLIPPED_VERTICALLY_FLAG);
    tileFlags->flippedDiagonally = (*gid & FLIPPED_DIAGONALLY_FLAG);
    tileFlags->rotatedHex120 = (*gid & ROTATED_HEXAGONAL_120_FLAG);

#ifdef debug
    printf("Flipped horizontally: %s\n", (tileFlags->flippedHorizontally == true) ? "true" : "false");
    printf("Flipped vertically: %s\n", (tileFlags->flippedVertically == true) ? "true" : "false");
    printf("Flipped diagonally: %s\n", (tileFlags->flippedDiagonally == true) ? "true" : "false");
    printf("Rotated Hex 120: %s\n", (tileFlags->rotatedHex120 == true) ? "true" : "false");
#endif

    // Clear all four flags
    *gid &= ~ALL_FLAGS;
}

static void drawTile(const unsigned int localID, TileSet *tileSet, Vector2 tilePos, TileFlags tileFlags, const char *tintColor)
{
    int tileX = (int) localID % tileSet->columns;
    int tileY = (int) (localID / tileSet->columns);

    Rectangle tileSrc = (Rectangle) {
        .x = (float) tileX * (float) tileSet->tileWidth,
        .y = (float) tileY * (float) tileSet->tileHeight,
        .width = (float) tileSet->tileWidth,
        .height = (float) tileSet->tileHeight
    };

    Rectangle tileDst = (Rectangle) {
        .x = tilePos.x,
        .y = tilePos.y,
        .width = (float) tileSet->tileWidth,
        .height = (float) tileSet->tileHeight
    };

    Vector2 origin = Vector2Zero();

    float rotation = 0.0f;

    if (tileFlags.flippedDiagonally)
    {
        rotation += 90.0f;
        tileSrc.width *= -1.0f;

        origin.x = (float) tileSet->tileWidth / 2.0f;
        origin.y = (float) tileSet->tileHeight / 2.0f;

        tileDst.x += origin.x;
        tileDst.y += origin.y;
    }

    if (tileFlags.flippedHorizontally) tileSrc.width *= -1.0f;
    if (tileFlags.flippedVertically) tileSrc.height *= -1.0f;

    DrawTexturePro(tileSet->tileset, tileSrc, tileDst, origin, rotation, hexToRGB(tintColor, 1.0f));
}

static void drawTileLayer(Layer *layer, TileMap *tilemap, Vector2 groupOffset)
{
    if (!layer->visible) return;

    int endColumn = layer->width;
    int endRow = layer->height;

    int startRow = 0;
    int startColumn = 0;

    int rowIncrement = 1;
    int columnIncrement = 1;

    if (strcmp(tilemap->renderOrder, "right-up") == 0)
    {
        endRow = -1;
        startRow = layer->height - 1;
        rowIncrement = -1;
    }
    else if (strcmp(tilemap->renderOrder, "left-down") == 0)
    {
        endColumn = -1;
        startColumn = layer->width - 1;
        columnIncrement = -1;
    }
    else if (strcmp(tilemap->renderOrder, "left-up") == 0)
    {
        endColumn = -1;
        startColumn = layer->width - 1;
        columnIncrement = -1;

        endRow = -1;
        startRow = layer->height - 1;
        rowIncrement = -1;
    }

    for (int i = startRow; i != endRow; i += rowIncrement)
    {
        for (int j = startColumn; j != endColumn; j += columnIncrement)
        {
            unsigned int gid = layer->data[i * tilemap->width + j];
            if (gid == 0) continue;

            TileFlags tileFlags = {0};
            evalFlippedFlags(&gid, &tileFlags);

            TileSet *tileSet = getTileSet(tilemap, gid);
            if (tileSet == NULL) continue;
            const unsigned int localID = gid - tileSet->firstGid;

            Vector2 tilePos = (Vector2) {
                .x = (float) j * (float) tilemap->tileWidth + (float) layer->offsetX + groupOffset.x,
                .y = (float) i * (float) tilemap->tileHeight + (float) layer->offsetY + groupOffset.y,
            };

            drawTile(localID, tileSet, tilePos, tileFlags, layer->tintColor);
        }
    }
}

static void drawImageLayer(Layer *layer, TileMap *tilemap, Vector2 groupOffset, Camera2D *camera)
{
    if (!layer->visible) return;

//    Vector2 wsOrigin = GetScreenToWorld2D(Vector2Zero(), *camera);
//    Vector2 wsBounds = GetScreenToWorld2D((Vector2) {.x = (float) GetScreenWidth(),.y = (float) GetScreenHeight()}, *camera);
//
//    Vector2 wsSize = Vector2Subtract(wsBounds, wsOrigin);
//
//    Rectangle wsScreen = (Rectangle) {
//            .x = wsOrigin.x,
//            .y = wsOrigin.y,
//            .width = wsSize.x,
//            .height = wsSize.y
//    };
//
//
//    Rectangle wsSrc = wsScreen;

    Rectangle imgSrc = (Rectangle) {
        .x = 0.0f,
        .y = 0.0f,
        .width = (float) layer->img.width,
        .height = (float) layer->img.height
    };

    Rectangle imgDst = (Rectangle) {
            .x = 0.0f + (float) layer->offsetX + groupOffset.x,
            .y = 0.0f + (float) layer->offsetY + groupOffset.y,
            .width = (float) layer->img.width,
            .height = (float) layer->img.height
    };

    DrawTexturePro(layer->img, imgSrc, imgDst, Vector2Zero(), 0.0f, hexToRGB(layer->tintColor, 1.0f));
}

static void drawObjectLayer(Layer *layer, TileMap *tilemap, Vector2 groupOffset)
{

}

static void drawLayer(Layer *layer, TileMap *tilemap, Vector2 offset, Camera2D *camera);

static void drawGroupLayer(Layer *layer, TileMap *tilemap, Vector2 groupOffset, Camera2D *camera)
{
    if (!layer->visible) return;

    for (int i = 0; i < layer->numOfLayers; i++)
    {
        Vector2 offset = (Vector2) {
               .x = (float) layer->offsetX + groupOffset.x,
               .y = (float) layer->offsetY + groupOffset.y,
        };

        drawLayer(&layer->layers[i], tilemap, offset, camera);
    }
}

static void drawLayer(Layer *layer, TileMap *tilemap, Vector2 offset, Camera2D *camera)
{
    if (strcmp(layer->type, "tilelayer") == 0) drawTileLayer(layer, tilemap, offset);
    else if (strcmp(layer->type, "imagelayer") == 0) drawImageLayer(layer, tilemap, offset, camera); // TODO repeat x and y
    else if (strcmp(layer->type, "objectlayer") == 0) drawObjectLayer(layer, tilemap, offset);
    else if (strcmp(layer->type, "grouplayer") == 0) drawGroupLayer(layer, tilemap, offset, camera);
}

void drawTileMap(TileMap *tilemap, Camera2D *camera)
{
    for (int i = 0; i < tilemap->numOfLayers; i++)
    {
        drawLayer(&tilemap->layers[i], tilemap, Vector2Zero(), camera);
    }
}
