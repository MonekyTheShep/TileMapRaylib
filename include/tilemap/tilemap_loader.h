#pragma once

#include "tilemap.h"

#include <stdlib.h>

#include <raylib.h>

void initTileMap(TileMap *tilemap, const char *path);
void cleanUpTileMap(TileMap *tileMap);
