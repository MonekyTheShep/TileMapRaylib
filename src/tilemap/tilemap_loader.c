#include "tilemap/tilemap_loader.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include <cjson/cJSON.h>

#include <raylib.h>
#include <raymath.h>

#define debug

static char *readJSONFile(const char *filename)
{
    FILE *file = fopen(filename, "rb");
    if (file == NULL)
    {
        perror("Error opening file");
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    char *buffer = calloc(size + 1, sizeof(char));

    if (buffer == NULL)
    {
        fprintf(stderr, "Error allocating memory for file buffer");
        fclose(file);
        return NULL;
    }

    fread(buffer, sizeof(char),size, file);

    fclose(file);

    buffer[size] = '\0';
    return buffer;
}

static bool setCJSONDouble(const cJSON *i, double *ptr, bool nullable)
{
    if (i == NULL || cJSON_IsNull(i))
        return nullable;

    if (cJSON_IsNumber(i))
    {
        *ptr = i->valuedouble;
        return true;
    }
    return false;
}

static bool setCJSONInteger(const cJSON *i, int *ptr, bool nullable)
{
    if (i == NULL || cJSON_IsNull(i))
        return nullable;

    if (cJSON_IsNumber(i))
    {
        *ptr = i->valueint;
        return true;
    }
    return false;
}

// CJSON doesn't seem to support unsigned ints above the SIGNED INT MAX
// so we have to compensate using the double value cast to unsigned int.
static bool setCJSONUInteger(const cJSON *i, unsigned int *ptr, bool nullable)
{
    if (i == NULL || cJSON_IsNull(i))
        return nullable;

    if (cJSON_IsNumber(i))
    {
        *ptr = (unsigned int) i->valuedouble;
        return true;
    }
    return false;
}

static bool setCJSONBool(const cJSON *i, bool *ptr, bool nullable)
{
    if (i == NULL || cJSON_IsNull(i))
        return nullable;

    if (cJSON_IsBool(i))
    {
        *ptr = i->valueint;
        return true;
    }
    return false;
}

static bool setCJSONString(const cJSON *i, char **ptr, bool nullable) {
    if (i == NULL || cJSON_IsNull(i)) {
        return nullable;
    }

    if (cJSON_IsString(i) && i->valuestring != NULL) {
        *ptr = strdup(i->valuestring);
        return true;
    }

    return false;
}

static bool isExistsCJSON(const cJSON *i)
{
    if (i != NULL || !cJSON_IsNull(i))
    {
        return true;
    }

    return false;
}

typedef enum TileMapStatus
{
    TILEMAP_LOADING,
    TILEMAP_SUCCESS,

    CJSON_ERR,

    TILE_RENDER_ORDER_ERR,
    TILE_WIDTH_ERR,
    TILE_HEIGHT_ERR,

    WIDTH_ERR,
    HEIGHT_ERR,

    LAYERS_ERR,
    LAYER_NAME_ERR,
    LAYER_TYPE_ERR,
    LAYER_TINT_COLOR_ERR,
    LAYER_IMAGE_ERR,
    LAYER_IMAGE_WIDTH_ERR,
    LAYER_IMAGE_HEIGHT_ERR,
    LAYER_WIDTH_ERR,
    LAYER_HEIGHT_ERR,
    LAYER_VISIBLE_ERR,
    LAYER_DATA_ERR,
    LAYER_REPEAT_X,
    LAYER_REPEAT_Y,
    LAYER_OFFSET_X,
    LAYER_OFFSET_Y,

    TILESET_ERR,
    TILESET_IMAGE_ERR,
    TILESET_IMAGE_WIDTH_ERR,
    TILESET_IMAGE_HEIGHT_ERR,
    TILESET_COLUMNS_ERR,
    TILESET_FIRST_GID_ERR,
    TILESET_TILE_COUNT_ERR,
    TILESET_TILE_WIDTH_ERR,
    TILESET_TILE_HEIGHT_ERR
} TileMapStatus;


static TileMapStatus parseTilemapRoot(cJSON *tilemapCJSON, TileMap *tilemap)
{
    const cJSON *renderOrder = cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "renderorder");
    const cJSON *tileWidth = cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "tilewidth");
    const cJSON *tileHeight = cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "tileheight");
    const cJSON *width =  cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "width");
    const cJSON *height = cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "height");

    if (!setCJSONString(renderOrder, &tilemap->renderOrder, false))
        return TILE_RENDER_ORDER_ERR;

#ifdef debug
    printf("Checking tilemap render order: %s\n", renderOrder->valuestring);
#endif

    if (!setCJSONInteger(tileWidth, &tilemap->tileWidth, false))
        return TILE_WIDTH_ERR;

#ifdef debug
    printf("Checking tile width: %d\n", tileWidth->valueint);
#endif

    if (!setCJSONInteger(tileHeight, &tilemap->tileHeight, false))
        return TILE_HEIGHT_ERR;

#ifdef debug
    printf("Checking tile height: %d \n", tileHeight->valueint);
#endif

    if (!setCJSONInteger(width, &tilemap->width, false))
        return WIDTH_ERR;

#ifdef debug
    printf("Checking width: %d\n", width->valueint);
#endif

    if (!setCJSONInteger(height, &tilemap->height, false))
        return HEIGHT_ERR;

#ifdef debug
    printf("Checking height: %d\n", height->valueint);
#endif

    return TILEMAP_LOADING;
}

static TileMapStatus parseLayers(const cJSON *obj, int tw, void *ptr, bool withinLayer)
{
    const cJSON *layers = cJSON_GetObjectItemCaseSensitive(obj, "layers");

    const cJSON *layer = NULL;

    const int numOfLayers = cJSON_GetArraySize(layers);

    if (!withinLayer)
    {
        TileMap *tilemap = (TileMap*) ptr;
        tilemap->numOfLayers = numOfLayers;
    }
    else
    {
        Layer *layerPtr = (Layer*) ptr;
        layerPtr->numOfLayers = numOfLayers;
    }

#ifdef debug
    printf("Checking num of layers: %d\n", numOfLayers);
#endif

    if(numOfLayers == 0)
        return TILEMAP_LOADING;

    Layer *layersBuffer = calloc(numOfLayers, sizeof(Layer));

    if (layersBuffer == NULL)
        return LAYERS_ERR;

    if (!withinLayer)
    {
        TileMap *tilemap = (TileMap*) ptr;
        tilemap->layers = layersBuffer;
    }
    else
    {
        Layer *layerPtr = (Layer*) ptr;
        layerPtr->layers = layersBuffer;
    }

#ifdef debug
    printf("\n");
#endif

    int index = 0;
    cJSON_ArrayForEach(layer, layers)
    {
        cJSON *nestedLayers = cJSON_GetObjectItemCaseSensitive(layer, "layers");
        cJSON *name = cJSON_GetObjectItemCaseSensitive(layer, "name");
        cJSON *type = cJSON_GetObjectItemCaseSensitive(layer, "type");
        cJSON *tintColor = cJSON_GetObjectItemCaseSensitive(layer, "tintcolor");
        cJSON *image = cJSON_GetObjectItemCaseSensitive(layer, "image");
        cJSON *width = cJSON_GetObjectItemCaseSensitive(layer, "width");
        cJSON *height = cJSON_GetObjectItemCaseSensitive(layer, "height");
        cJSON *imageWidth = cJSON_GetObjectItemCaseSensitive(layer, "imagewidth");
        cJSON *imageHeight = cJSON_GetObjectItemCaseSensitive(layer, "imageheight");
        cJSON *visible = cJSON_GetObjectItemCaseSensitive(layer, "visible");
        cJSON *repeatX = cJSON_GetObjectItemCaseSensitive(layer, "repeatx");
        cJSON *repeatY = cJSON_GetObjectItemCaseSensitive(layer, "repeaty");
        cJSON *offsetX = cJSON_GetObjectItemCaseSensitive(layer, "offsetx");
        cJSON *offsetY = cJSON_GetObjectItemCaseSensitive(layer, "offsety");
        cJSON *data = cJSON_GetObjectItemCaseSensitive(layer, "data");

        if(!setCJSONString(name, &layersBuffer[index].name, false))
            return LAYER_NAME_ERR;

#ifdef debug
        printf("Checking layer %d name: %s\n", index, name->valuestring);
#endif

        if(!setCJSONString(image, &layersBuffer[index].image, true))
            return LAYER_IMAGE_ERR;

#ifdef debug
        if (image != NULL && image->valuestring != NULL) printf("Checking layer %d image: %s\n", index, image->valuestring);
#endif

        if(!setCJSONString(tintColor, &layersBuffer[index].tintColor, true))
            return LAYER_TINT_COLOR_ERR;

#ifdef debug
        if (tintColor != NULL && tintColor->valuestring != NULL) printf("Checking layer %d tint color: %s\n", index, tintColor->valuestring);
#endif

        if(!setCJSONString(type, &layersBuffer[index].type, false))
            return LAYER_TYPE_ERR;

#ifdef debug
        printf("Checking layer %d type: %s\n", index, type->valuestring);
#endif

        if (!setCJSONInteger(width, &layersBuffer[index].width, true))
            return LAYER_WIDTH_ERR;

#ifdef debug
        if (width != NULL && !cJSON_IsNull(width))  printf("Checking layer %d width: %d\n", index, width->valueint);
#endif

        if (!setCJSONInteger(height, &layersBuffer[index].height, true))
            return LAYER_HEIGHT_ERR;

#ifdef debug
        if (height != NULL && !cJSON_IsNull(height)) printf("Checking layer %d height: %d\n", index, height->valueint);
#endif

        if (!setCJSONInteger(imageWidth, &layersBuffer[index].imageWidth, true))
            return LAYER_IMAGE_WIDTH_ERR;

#ifdef debug
        if (imageWidth != NULL && !cJSON_IsNull(imageWidth))  printf("Checking layer %d image width: %d\n", index, imageWidth->valueint);
#endif

        if (!setCJSONInteger(imageHeight, &layersBuffer[index].imageHeight, true))
            return LAYER_IMAGE_HEIGHT_ERR;

#ifdef debug
        if (imageHeight != NULL && !cJSON_IsNull(imageHeight)) printf("Checking layer %d image height: %d\n", index, imageHeight->valueint);
#endif

        if (!setCJSONBool(visible, &layersBuffer[index].visible, false))
            return LAYER_VISIBLE_ERR;

#ifdef debug
        printf("Checking layer %d visible: %d\n", index, visible->valueint);
#endif

        if (!setCJSONDouble(offsetX, &layersBuffer[index].offsetX, true))
            return LAYER_OFFSET_X;

#ifdef debug
        if (offsetX != NULL && !cJSON_IsNull(offsetX)) printf("Checking layer %d offset x: %d\n", index, offsetX->valueint);
#endif

        if (!setCJSONDouble(offsetY, &layersBuffer[index].offsetY, true))
            return LAYER_OFFSET_Y;

#ifdef debug
        if (offsetY != NULL && !cJSON_IsNull(offsetY)) printf("Checking layer %d offset y: %d\n", index, offsetY->valueint);
#endif

        if (!setCJSONBool(repeatX, &layersBuffer[index].repeatX, true))
            return LAYER_REPEAT_X;

#ifdef debug
        if (repeatX != NULL && !cJSON_IsNull(repeatX)) printf("Checking layer %d repeat x: %d\n", index, repeatX->valueint);
#endif

        if (!setCJSONBool(repeatY, &layersBuffer[index].repeatY, true))
            return LAYER_REPEAT_Y;

#ifdef debug
        if (repeatY != NULL && !cJSON_IsNull(repeatY)) printf("Checking layer %d repeat x: %d\n", index, repeatY->valueint);
#endif

        int dataLength =  cJSON_GetArraySize(data);

#ifdef debug
        printf("Checking data length: %d\n", dataLength);
#endif

        if (dataLength == 0) goto skip;

        unsigned int *dataBuffer = calloc(dataLength, sizeof(unsigned int));

        if (dataBuffer == NULL)
            return LAYER_DATA_ERR;

        for (int i = 0; i < dataLength; i++)
        {
            cJSON *item = cJSON_GetArrayItem(data, i);

            if (!setCJSONUInteger(item, &dataBuffer[i], false))
            {
                free(dataBuffer);
                return LAYER_DATA_ERR;
            }

#ifdef debug
            printf("%u,", (unsigned int) item->valuedouble);
            if ((i + 1) % (tw) == 0)
            {
                printf("\n");
            }
#endif
        }

        layersBuffer[index].data = dataBuffer;

        skip:
            if (nestedLayers != NULL && !cJSON_IsNull(nestedLayers))
            {
                parseLayers(layer, tw, &layersBuffer[index], true);
            }

            index++;
#ifdef debug
            printf("\n");
#endif
    }

    return TILEMAP_LOADING;
}

static TileMapStatus parseTileset(cJSON *tilemapCJSON, TileMap *tilemap)
{
    const cJSON *tilesets = cJSON_GetObjectItemCaseSensitive(tilemapCJSON, "tilesets");
    const cJSON *tileset = NULL;

    const int numOfTilesets = cJSON_GetArraySize(tilesets);
    tilemap->numOfTilesets = numOfTilesets;

#ifdef debug
    printf("Checking num of tilesets: %d\n", numOfTilesets);
#endif

    if(numOfTilesets == 0)
        return TILEMAP_LOADING;

    TileSet *tilesetsBuffer = calloc(numOfTilesets, sizeof(TileSet));

    if (tilesetsBuffer == NULL)
        return TILESET_ERR;

#ifdef debug
    printf("\n");
#endif
    int index = 0;

    cJSON_ArrayForEach(tileset, tilesets)
    {
        const cJSON *image =  cJSON_GetObjectItemCaseSensitive(tileset, "image");
        const cJSON *imageWidth =  cJSON_GetObjectItemCaseSensitive(tileset, "imagewidth");
        const cJSON *imageHeight = cJSON_GetObjectItemCaseSensitive(tileset, "imageheight");

        const cJSON *columns = cJSON_GetObjectItemCaseSensitive(tileset, "columns");

        const cJSON *firstGid = cJSON_GetObjectItemCaseSensitive(tileset, "firstgid");

        const cJSON *tileCount = cJSON_GetObjectItemCaseSensitive(tileset, "tilecount");
        const cJSON *tileWidth = cJSON_GetObjectItemCaseSensitive(tileset, "tilewidth");
        const cJSON *tileHeight = cJSON_GetObjectItemCaseSensitive(tileset, "tileheight");

        if(!setCJSONString(image, &tilesetsBuffer[index].image, false))
            return TILESET_IMAGE_ERR;

#ifdef debug
        printf("Checking tileset image: %s \n", image->valuestring);
#endif

        if (!setCJSONInteger(imageWidth, &tilesetsBuffer[index].imageWidth, false))
            return TILESET_IMAGE_WIDTH_ERR;

#ifdef debug
        printf("Checking tileset image width: %d \n", imageWidth->valueint);
#endif

        if (!setCJSONInteger(imageHeight, &tilesetsBuffer[index].imageHeight, false))
            return TILESET_IMAGE_HEIGHT_ERR;

#ifdef debug
        printf("Checking tileset image height: %d \n", imageHeight->valueint);
#endif

        if (!setCJSONInteger(columns, &tilesetsBuffer[index].columns, false))
            return TILESET_COLUMNS_ERR;

#ifdef debug
        printf("Checking tileset tile columns: %d \n", columns->valueint);
#endif

        if (!setCJSONUInteger(firstGid, &tilesetsBuffer[index].firstGid, false))
            return TILESET_FIRST_GID_ERR;

#ifdef debug
        printf("Checking tileset first gid: %d \n", firstGid->valueint);
#endif

        if (!setCJSONInteger(tileCount, &tilesetsBuffer[index].tileCount, false))
            return TILESET_TILE_COUNT_ERR;

#ifdef debug
        printf("Checking tileset tile count: %d \n", tileCount->valueint);
#endif

        if (!setCJSONInteger(tileWidth, &tilesetsBuffer[index].tileWidth, false))
            return TILESET_TILE_WIDTH_ERR;

#ifdef debug
        printf("Checking tileset tile width: %d \n", tileWidth->valueint);
#endif

        if (!setCJSONInteger(tileHeight, &tilesetsBuffer[index].tileHeight, false))
            return TILESET_TILE_HEIGHT_ERR;

#ifdef debug
        printf("Checking tileset tile height: %d \n", tileHeight->valueint);
#endif

        index++;
    }

    tilemap->tilesets = tilesetsBuffer;

    return TILEMAP_LOADING;
}

static void initLayer(Layer *layer)
{
    if (layer->image != NULL)
    {
        char fullPath[256];
        strcpy(fullPath, ASSETS_PATH);
        layer->img = LoadTexture(strcat(fullPath, layer->image));
    }

    for (int j = 0; j < layer->numOfLayers; j++)
    {
        initLayer(&layer->layers[j]);
    }
}

static void initLayers(TileMap *tilemap)
{
    for (int i = 0; i < tilemap->numOfLayers; i++)
    {
        initLayer(&tilemap->layers[i]);
    }
}

static void initTileSets(TileMap *tilemap)
{
    for (int i = 0; i < tilemap->numOfTilesets; i++)
    {
        char fullPath[256];
        strcpy(fullPath, ASSETS_PATH);
        tilemap->tilesets[i].tileset = LoadTexture(strcat(fullPath, tilemap->tilesets[i].image));
    }
}

// If GID are out of order the getTileSet function will not work.
static void sortTileSetsGID(TileMap *tilemap)
{
    bool swapped = false;
    for (int i = 0; i < tilemap->numOfTilesets; i++)
    {
        for (int j = 0; j < tilemap->numOfTilesets - i - 1; j++)
        {
            if (tilemap->tilesets[j].firstGid > tilemap->tilesets[j + 1].firstGid)
            {
                TileSet temp = tilemap->tilesets[j + 1];
                tilemap->tilesets[j + 1] = tilemap->tilesets[j];
                tilemap->tilesets[j] = temp;
                swapped = true;
            }
        }

        if (!swapped) break;
    }
}

static const char *getTileMapError(TileMapStatus status)
{
    switch (status)
    {
        case CJSON_ERR: return "Error occurred during parsing or loading JSON file to CJSON!";

        case TILE_RENDER_ORDER_ERR: return "Error occurred loading tile render order!";

        case TILE_WIDTH_ERR: return "Error occurred loading tile width!";
        case TILE_HEIGHT_ERR: return "Error occurred loading tile height!";

        case WIDTH_ERR: return "Error occurred loading width!";
        case HEIGHT_ERR: return "Error occurred loading height";

        case LAYERS_ERR: return "Error occurred allocating layers buffer!";
        case LAYER_NAME_ERR: return "Error occurred loading layer name!";
        case LAYER_TYPE_ERR: return "Error occurred loading layer type!";
        case LAYER_TINT_COLOR_ERR: return "Error occurred loading layer tint color!";
        case LAYER_IMAGE_ERR: return "Error occurred loading layer image!";
        case LAYER_IMAGE_WIDTH_ERR: return "Error occurred loading layer image width!";
        case LAYER_IMAGE_HEIGHT_ERR: return "Error occurred loading layer image height!";
        case LAYER_WIDTH_ERR: return "Error occurred loading layer width!";
        case LAYER_HEIGHT_ERR: return "Error occurred loading layer height!";
        case LAYER_VISIBLE_ERR: return "Error occurred loading layer visible boolean!";
        case LAYER_DATA_ERR: return "Error allocating layer data buffer!";
        case LAYER_REPEAT_X: return "Error allocating layer repeat x!";
        case LAYER_REPEAT_Y: return "Error allocating layer repeat y!";
        case LAYER_OFFSET_X: return "Error allocating layer offset x!";
        case LAYER_OFFSET_Y: return "Error allocating layer offset y!";

        case TILESET_ERR: return "Error occurred allocating tilest buffer!";
        case TILESET_IMAGE_ERR: return "Error occurred loading tileset image!";
        case TILESET_IMAGE_WIDTH_ERR: return "Error occurred loading tileset image width!";
        case TILESET_IMAGE_HEIGHT_ERR: return "Error occurred loading tileset image height!";
        case TILESET_COLUMNS_ERR: return "Error occurred loading tileset columns!";
        case TILESET_FIRST_GID_ERR: return "Error occurred loading tileset first gid!";
        case TILESET_TILE_COUNT_ERR: return "Error occurred loading tileset tile count!";
        case TILESET_TILE_WIDTH_ERR: return "Error occurred loading tilest tile width!";
        case TILESET_TILE_HEIGHT_ERR: return "Error occurred loading tilest tile height!";
        default: return "Unknown error occurred!";
    }
}

#define ERR_CHECK if (status != TILEMAP_LOADING) goto end;

void initTileMap(TileMap *tilemap, const char *path)
{
    memset(tilemap, 0, sizeof(TileMap));

    char *tilemapJSON = readJSONFile(path);

    cJSON *tilemapCJSON = cJSON_Parse(tilemapJSON);
    TileMapStatus status = TILEMAP_LOADING;

    if (tilemapCJSON == NULL)
    {
        status = CJSON_ERR;

        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr == NULL) goto end;
        fprintf(stderr, "Error before: %s\n", error_ptr);
    }

    status = parseTilemapRoot(tilemapCJSON, tilemap);
    ERR_CHECK

    status = parseLayers(tilemapCJSON, tilemap->width, tilemap, false);
    ERR_CHECK
    initLayers(tilemap);

    status = parseTileset(tilemapCJSON, tilemap);
    ERR_CHECK
    initTileSets(tilemap);
    sortTileSetsGID(tilemap);

    status = TILEMAP_SUCCESS;

    end:
        cJSON_Delete(tilemapCJSON);
        free(tilemapJSON);
        if (status != TILEMAP_SUCCESS)
        {
            const char *errorString = getTileMapError(status);

            fprintf(stderr, "%s\n", errorString);
            exit(1); // Exit the program if the tilemap fails to load fully
        }
}

static void cleanUpLayer(Layer *layer)
{
    UnloadTexture(layer->img);
    free(layer->name);
    free(layer->tintColor);
    free(layer->type);
    free(layer->image);
    free(layer->data);

    for (int j = 0; j < layer->numOfLayers; j++)
    {
        cleanUpLayer(&layer->layers[j]);
    }
}

void cleanUpTileMap(TileMap *tilemap)
{
    for (int i = 0; i < tilemap->numOfLayers; i++)
    {
        cleanUpLayer(&tilemap->layers[i]);

        free(tilemap->layers[i].layers);
    }

    for (int i = 0; i < tilemap->numOfTilesets; i++)
    {
        UnloadTexture(tilemap->tilesets[i].tileset);
        free(tilemap->tilesets[i].image);
    }

    free(tilemap->layers);
    free(tilemap->tilesets);
}
