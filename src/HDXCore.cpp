
#include <algorithm>
#include <memory>
#include <vector>
#include <climits>

#include "HDXCore.h"


Scene::Scene() {
    this->currentSystemSupport = SYSTEMSUPPORTED::NONE;
    this->bgLayers = new Layer[10]();
    this->bgLayerSize = 10;
    this->spriteLayers = new Layer[10]();
    this->spriteLayerSize = 10;
    this->bitmaps = new Bitmap[bitmapLayerSize]();
}

Scene::~Scene(){
    if (this->bgLayers != NULL){

        for (int i = 0; i < this->bgLayerSize; i++){
            if (!this->bgLayers[i].isActive) continue;

            Layer* currentLayer = &this->bgLayers[i];
            this->bgLayers[i].isActive = false;
            
            delete[] currentLayer->map.positions;
            delete[] currentLayer->map.palette;
            currentLayer->map.positions = nullptr;
            currentLayer->map.palette = nullptr;

        }
    
        delete[] this->bgLayers;
        
        this->bgLayers = nullptr;
    }

    if (this->spriteLayers != NULL) {

        for (int i = 0; i < this->spriteLayerSize; i++) {
            if (!this->spriteLayers[i].isActive) continue;

            Layer* currentLayer = &this->spriteLayers[i];
            this->spriteLayers[i].isActive = false;

            delete[] currentLayer->map.positions;
            delete[] currentLayer->map.palette;
            currentLayer->map.positions = nullptr;
            currentLayer->map.palette = nullptr;

        }

        delete[] this->spriteLayers;

        this->spriteLayers = nullptr;
    }
    
    delete[] this->bitmaps;
    this->bitmaps = nullptr;

    delete[] globalBGPalette;
    delete[] globalSpritePalette;

}

void Scene::loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){
    if (layerRefrence < 0 ||layerRefrence >= bgLayerSize)
        return;

    Layer* currentLayer = &bgLayers[layerRefrence];

    currentLayer->loadLayer(
        path,
        role,
        is8bpp,
        layerRefrence,
        priority,
        config.sharedPalette ? globalBGPalette : nullptr
    );

    // First layer establishes the global palette.
    if (config.sharedPalette && globalBGPalette == nullptr) {
        globalBGPalette = new Centroid[256];

        std::copy_n(
            currentLayer->map.palette,
            256,
            globalBGPalette
        );
    }



}

void Scene::loadSpriteLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){

    if (layerRefrence < 0 ||
        layerRefrence >= spriteLayerSize)
        return;

    Layer* currentLayer = &spriteLayers[layerRefrence];

    LayerConfig newConfig = { true, false, true };

    currentLayer->isSplit = false;
    currentLayer->updateLayerConfig(newConfig);

    currentLayer->loadLayer(
        path,
        role,
        is8bpp,
        layerRefrence,
        priority,
        config.sharedPalette ? globalSpritePalette : nullptr
    );

    if (config.sharedPalette && globalSpritePalette == nullptr) {
        globalSpritePalette = new Centroid[256];

        std::copy_n(
            currentLayer->map.palette,
            256,
            globalSpritePalette
        );
    }
}

bool Scene::splitSprite(int index, int x, int y) {
    if (index < 0 || index >= spriteLayerSize)
        return false;

    Layer& layer = spriteLayers[index];

    if (!layer.isActive)
        return false;

    if (x <= 0 || y <= 0)
        return false;

    if (x % 8 != 0 || y % 8 != 0)
        return false;

    if (layer.map.width % x != 0 ||
        layer.map.height % y != 0)
        return false;

    layer.split(x, y);

    return true;
}

Layer Scene::exportLayer(int layerRefrence, ROLE role){
    if (role == ROLE::SPRITE) {
        if (this->spriteLayers == NULL|| !this->spriteLayers[layerRefrence].isActive)return Layer();
        return this->spriteLayers[layerRefrence];
    }

    return Layer();
}

/*
    Will loop through the layers but really only works for mode 0
*/


GBAOutput Scene::gbaData(){
    
    GBAOutput data = {};
    constexpr int paletteSize = 256;

  
    for (int j = 0; j < this->bgLayerSize; j++){
        if (!this->bgLayers[j].isActive) continue;

        for (int i = 0; i < paletteSize; i++) {
            uint16_t color = bgr(this->bgLayers[j].map.palette[i].pixel);

            data.paletteRam[i * 2] = color & 0xFF;
            data.paletteRam[i * 2 + 1] = color >> 8;
        }




        for (const Tile& tile : this->bgLayers[j].map.tileset.tiles) {

            uint32_t offset = TILESET_OFFSET + tile.tileId * TILE_SIZE;


            for (int i = 0; i < TILE_SIZE; i++) {
                data.vram[offset + i] =
                    static_cast<uint8_t>(tile.pixelsI[i]);
            }
        }


        int tileHeight = this->bgLayers[j].map.height / 8;
        int tileWidth = this->bgLayers[j].map.width / 8;

        int blocksPerRow = (tileWidth + 31) / 32;

        for (int y = 0; y < tileHeight; y++) {
            for (int x = 0; x < tileWidth; x++) {

                int screenBlock =
                    (y / 32) * blocksPerRow + (x / 32);

                int localIndex =
                    (y % 32) * 32 + (x % 32);

                uint32_t offset =
                    TILEMAP_OFFSET +
                    screenBlock * 0x800 +
                    localIndex * 2;

                const auto& position =
                    this->bgLayers[j].map.positions[y * tileWidth + x];

                uint16_t tileNumber = position.tileNumber & 0x3FF;

                tileNumber |= (static_cast<uint16_t>(position.hflip) << 10);
                tileNumber |= (static_cast<uint16_t>(position.vflip) << 11);

                data.vram[offset] = tileNumber & 0xFF;
                data.vram[offset + 1] = tileNumber >> 8;
            }
        }

        uint8_t bgSize = (this->bgLayers[0].map.width > 256) | ((this->bgLayers[0].map.height > 256) << 1);

        uint16_t bg0cnt =
            (CHAR_BASE_BLOCK << 2) |
            (1 << 7) |                  // 8bpp
            (SCREEN_BASE_BLOCK << 8) |
            (bgSize << 14);

        data.registers[0x08] = bg0cnt & 0xFF;
        data.registers[0x09] = bg0cnt >> 8;

    }
    
   

    uint16_t dispcnt =
        (0 << 0) |  // BG Mode 0
        (1 << 8);   // Enable BG0

    data.registers[0x00] = dispcnt & 0xFF;
    data.registers[0x01] = dispcnt >> 8;
    

    return data;
}



void Layer::loadLayer(
    std::string path,
    ROLE role,
    bool is8bpp,
    int layerRefrence,
    int priority,
    const Centroid* palette
) {
    int width, height, channels;

    unsigned char* data = stbi_load(
        path.c_str(), &width, &height, &channels, 4
    );

    if (!data) {
        std::cout << "Didn't load png\n";
        exit(1);
    }

    // Current tile generation requires multiples of 8.
    if (width % 8 != 0 || height % 8 != 0) {
        stbi_image_free(data);
        std::cout << "Invalid tile dimensions\n";
        exit(1);
    }

    this->sourcePath = path;
    this->role = role;
    this->is8bpp = is8bpp;
    this->postion = layerRefrence;
    this->priority = priority;

    size_t pos = path.find_last_of("/\\");

    std::string file =
        (pos == std::string::npos)
        ? path : path.substr(pos + 1);

    size_t dotPos = file.find_last_of(".");

    std::string name =
        (dotPos == std::string::npos)
        ? file : file.substr(0, dotPos);

    Pixel* tempArray =
        rawImageToPixelArray(data, width, height);

    stbi_image_free(data);

    Centroid* generatedPalette = nullptr;

    // Only generate centroids if no palette was provided.
    if (palette == nullptr) {
        generatedPalette = createCentroids(
            tempArray, width, height, config.transpart
        );

        palette = generatedPalette;
    }

    int* indexedImage = createIndexedImage(
        tempArray, width, height,
        palette, config.transpart
    );

    TileMap newMap = createTileMap(
        indexedImage, name, width, height,
        4, palette, config.indivisualTileFlip
    );

    // Clear the previous data when reloading.
    delete[] this->map.positions;
    delete[] this->map.palette;

    this->map = newMap;

    this->paletteLoaded = true;
    this->isActive = true;

    delete[] generatedPalette;
    delete[] indexedImage;
    delete[] tempArray;

    std::cout << "Tileset size: "
        << this->map.tileset.tiles.size()
        << "\n";
}
void Layer::split(int x, int y){
    isSplit = true;
    splitX = x;
    splitY = y;



}

void Layer::updateLayerConfig(LayerConfig newConfig){
    this->config = newConfig;
}

tilePositon* Layer::exportTileMap() const {
    if (!map.positions || map.width <= 0 || map.height <= 0)
        return nullptr;

    if (map.width % 8 != 0 || map.height % 8 != 0)
        return nullptr;

    int tileWidth = map.width / 8;
    int tileHeight = map.height / 8;
    int tileCount = tileWidth * tileHeight;

    // Export the original tilemap if not split.
    if (!isSplit) {
        tilePositon* output = new tilePositon[tileCount];

        std::copy_n(map.positions, tileCount, output);

        return output;
    }

    // Validate split dimensions.
    if (splitX <= 0 || splitY <= 0)
        return nullptr;

    if (splitX % 8 != 0 || splitY % 8 != 0)
        return nullptr;

    if (map.width % splitX != 0 || map.height % splitY != 0)
        return nullptr;

    int splitTileWidth = splitX / 8;
    int splitTileHeight = splitY / 8;

    int splitsX = map.width / splitX;
    int splitsY = map.height / splitY;

    tilePositon* output = new tilePositon[tileCount];

    int index = 0;

    // Iterate through each split region.
    for (int sy = 0; sy < splitsY; sy++) {
        for (int sx = 0; sx < splitsX; sx++) {

            // Iterate through each tile within the region.
            for (int y = 0; y < splitTileHeight; y++) {
                for (int x = 0; x < splitTileWidth; x++) {

                    int sourceX = sx * splitTileWidth + x;
                    int sourceY = sy * splitTileHeight + y;

                    int sourceIndex = sourceY * tileWidth + sourceX;

                    output[index++] = map.positions[sourceIndex];
                }
            }
        }
    }

    return output;
}

int Layer::getSpriteCount() const {
    if (!isSplit)
        return 1;

    return (map.width / splitX) * (map.height / splitY);
}


Bitmap::~Bitmap() {
    delete[] pixels;
    delete[] indexedPixels;
    delete[] palette;
}

bool Bitmap::loadBitmap(const std::string& path) {
    int channels;
    int newWidth, newHeight;

    unsigned char* data = stbi_load(
        path.c_str(), &newWidth, &newHeight, &channels, 4
    );

    if (!data) {
        std::cout << "Failed to load bitmap\n";
        return false;
    }

    delete[] pixels;

    width = newWidth;
    height = newHeight;

    pixels = rawImageToPixelArray(data, width, height);

    stbi_image_free(data);

    return true;
}

const Pixel* Bitmap::exportPixels() const {
    return pixels;
}

int Bitmap::getPixelCount() const {
    return width * height;
}


void Layer::reloadLayer(const Centroid* palette) {
    if (sourcePath.empty())
        return;

    loadLayer(
        sourcePath,
        role,
        is8bpp,
        postion,
        priority,
        palette
    );
}

bool Layer::usesTransparency() const {
    return config.transpart;
}

void Scene::updateSceneConfig(SceneConfig newConfig) {
    this->config = newConfig;
}

void Scene::reloadPalette(ROLE role) {
    if (!config.sharedPalette)
        return;

    if (role != ROLE::BGHDA && role != ROLE::SPRITE)
        return;

    Layer* layers =
        role == ROLE::SPRITE ? spriteLayers : bgLayers;

    int layerCount =
        role == ROLE::SPRITE ? spriteLayerSize : bgLayerSize;

    Centroid*& globalPalette =
        role == ROLE::SPRITE
        ? globalSpritePalette
        : globalBGPalette;

    std::vector<Pixel> combinedPixels;

    bool transparency = role == ROLE::SPRITE;

    // Reload the original images.
    for (int i = 0; i < layerCount; i++) {
        if (!layers[i].isActive)
            continue;

        if (layers[i].usesTransparency() != transparency) {
            std::cout << "Incompatible transparency settings\n";
            return;
        }

        Bitmap bitmap;

        if (!bitmap.loadBitmap(layers[i].sourcePath))
            return;

        if (bitmap.width % 8 != 0 ||
            bitmap.height % 8 != 0)
            return;

        const Pixel* pixels = bitmap.exportPixels();

        combinedPixels.insert(
            combinedPixels.end(),
            pixels,
            pixels + bitmap.getPixelCount()
        );
    }

    if (combinedPixels.empty() ||
        combinedPixels.size() > INT_MAX)
        return;

    // Generate one palette using all the original pixels.
    Centroid* newPalette = createCentroids(
        combinedPixels.data(),
        static_cast<int>(combinedPixels.size()),
        1,
        transparency
    );

    delete[] globalPalette;
    globalPalette = newPalette;

    // Regenerate each layer using the new palette.
    for (int i = 0; i < layerCount; i++) {
        if (!layers[i].isActive)
            continue;

        layers[i].reloadLayer(globalPalette);
    }
}

GBASystem::GBASystem(){
    SceneConfig config;
    config.sharedPalette = true;
    config.sharedTileSet = false;
    scene.updateSceneConfig(config);

}

bool GBASystem::loadBackground(std::string path, int index){
    return this->loadLayer(path,ROLE::BGHDA,true,index, index);
}

bool GBASystem::loadSprite(std::string path, int index){
    return this->loadLayer(path, ROLE::SPRITE, true, index, 0);
}

bool GBASystem::loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){
    if (role != ROLE::BGHDA &&
        role != ROLE::SPRITE)
        return false;

    if (priority < 0 || priority > 3)
        return false;

    if (role == ROLE::BGHDA) {
        if (layerRefrence < 0 || layerRefrence >= 4)
            return false;

        scene.loadLayer(
            path, role, is8bpp,
            layerRefrence, priority
        );
    }
    else {
        if (layerRefrence < 0 || layerRefrence >= scene.spriteCapacity()) return false;
        scene.loadSpriteLayer(
            path, role, is8bpp,
            layerRefrence, priority
        );
    }

    return true;
}

bool GBASystem::splitSprite(int index, int width, int height) {
    if (!validSpriteSize(width, height))
        return false;

    return scene.splitSprite(index, width, height);
}

bool GBASystem::loadBitmap(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){
    if (role != ROLE::BITMAP)return false;
    
    return true;
}

bool GBASystem::validateScene() const {
    int bgCount = scene.getLayerCount(ROLE::BGHDA);
    int bitmapCount = scene.getLayerCount(ROLE::BITMAP);
    int spriteCount = scene.getLayerCount(ROLE::SPRITE);

    if (bgCount > 4 || bitmapCount > 1)
        return false;

    if (bgCount > 0 && bitmapCount > 0)
        return false;

    if (bgCount == 0 &&
        bitmapCount == 0 &&
        spriteCount == 0)
        return false;

    return true;
}

void GBASystem::generateData() {
    data = GBAOutput{};

    if (!validateScene())
        return;

    int selectedMode = modeCheck();

    if (selectedMode == -1)
        return;

    mode = selectedMode;

    switch (mode) {
    case 0: {
        if (!scene.getLayerCount(ROLE::BGHDA)) break;
        const Layer* bg = scene.getLayer(0, ROLE::BGHDA);

        if (!bg || scene.getLayerCount(ROLE::BGHDA) != 1)
            return;

        // Prevent tiles from overlapping the tilemap.
        if (bg->map.tileset.tiles.size() >
            (TILEMAP_OFFSET - TILESET_OFFSET) / TILE_SIZE)
            return;

        data = scene.gbaData();
        break;
    }

    case 3:
        generateBitmapData();
        break;
    }

    if (scene.getLayerCount(ROLE::SPRITE) && !generateSpriteData())
        std::cerr << "Invalid sprite dimensions or OBJ memory capacity exceeded\n";
}

const GBAOutput& GBASystem::getData() const{
    // TODO: insert return statement here
    return data;
}

int GBASystem::modeCheck() {
    int bgCount = scene.getLayerCount(ROLE::BGHDA);
    int bitmapCount = scene.getLayerCount(ROLE::BITMAP);

    if (bitmapCount > 1)
        return -1;

    if (bitmapCount > 0 && bgCount > 0)
        return -1;

    if (bitmapCount == 1)
        return 3;

    return 0;
}


bool Scene::loadBitmap(std::string path, int index) {
    if (index < 0 || index >= bitmapLayerSize)
        return false;

    Bitmap& bitmap = bitmaps[index];

    if (!bitmap.loadBitmap(path))
        return false;

    bitmap.isActive = true;

    return true;
}

const Layer* Scene::getLayer(int index, ROLE role) const {
    if (index < 0)
        return nullptr;

    if (role == ROLE::BGHDA) {
        if (index >= bgLayerSize)
            return nullptr;

        if (bgLayers[index].isActive)
            return &bgLayers[index];
    }

    if (role == ROLE::SPRITE) {
        if (index >= spriteLayerSize)
            return nullptr;

        if (spriteLayers[index].isActive)
            return &spriteLayers[index];
    }

    return nullptr;
}

const Bitmap* Scene::getBitmap(int index) const {
    if (index < 0 || index >= bitmapLayerSize)
        return nullptr;

    if (!bitmaps[index].isActive)
        return nullptr;

    return &bitmaps[index];
}

int Scene::getLayerCount(ROLE role) const {
    int count = 0;

    if (role == ROLE::BGHDA) {
        for (int i = 0; i < bgLayerSize; i++) {
            if (bgLayers[i].isActive)
                count++;
        }
    }

    else if (role == ROLE::SPRITE) {
        for (int i = 0; i < spriteLayerSize; i++) {
            if (spriteLayers[i].isActive)
                count++;
        }
    }

    else if (role == ROLE::BITMAP) {
        for (int i = 0; i < bitmapLayerSize; i++) {
            if (bitmaps[i].isActive)
                count++;
        }
    }

    return count;
}


// Rows are ATTR0 shape, columns are ATTR1 size.
static int spriteFormat(int width, int height) {
    static constexpr int dimensions[3][4][2] = {
        {{8,8}, {16,16}, {32,32}, {64,64}},
        {{16,8}, {32,8}, {32,16}, {64,32}},
        {{8,16}, {8,32}, {16,32}, {32,64}}
    };
    for (int shape = 0; shape < 3; ++shape)
        for (int size = 0; size < 4; ++size)
            if (dimensions[shape][size][0] == width && dimensions[shape][size][1] == height)
                return shape * 4 + size;
    return -1;
}

bool GBASystem::validSpriteSize(int width, int height) const {
    return spriteFormat(width, height) >= 0;
}

bool GBASystem::generateSpriteData() {
    if (!scene.getLayerCount(ROLE::SPRITE)) return false;
    // Bitmap modes reserve the lower half of OBJ VRAM.
    const int start = scene.getLayerCount(ROLE::BITMAP) ? 0x14000 : 0x10000;
    int address = start;
    int object = 0;
    GBAOutput next = data;
    std::fill_n(next.oam, sizeof next.oam, 0);
    for (int i = 0; i < 128; ++i) next.oam[i * 8 + 1] = 2; // Disable unused objects.

    for (int i = 0; i < scene.spriteCapacity(); ++i) {
        const Layer* layer = scene.getLayer(i, ROLE::SPRITE);
        if (!layer) continue;
        const auto& map = layer->map;
        const int w = layer->isSplit ? layer->splitX : map.width;
        const int h = layer->isSplit ? layer->splitY : map.height;
        const int format = spriteFormat(w, h);
        const int count = layer->getSpriteCount();
        if (format < 0 || count > 128 - object ||
            count * w * h > int(sizeof next.vram) - address) return false;

        // All sprite layers share the OBJ palette. Index zero is transparent.
        if (object == 0) {
            for (int j = 0; j < 256; ++j) {
                uint16_t color = bgr(map.palette[j].pixel);
                next.paletteRam[512 + j * 2] = color & 255;
                next.paletteRam[513 + j * 2] = color >> 8;
            }
        }

        std::unique_ptr<tilePositon[]> positions(layer->exportTileMap());
        if (!positions) return false;
        std::vector<const Tile*> tiles(map.tileset.tiles.size());
        for (const auto& tile : map.tileset.tiles) tiles.at(tile.tileId) = &tile;
        int pos = 0;
        for (int n = 0; n < count; ++n, ++object) {
            auto attr = next.oam + object * 8;
            // X, Y and priority remain zero for the caller to set.
            attr[1] = 0x20 | ((format / 4) << 6);
            attr[3] = (format % 4) << 6;
            const int tileNumber = (address - 0x10000) / 32;
            attr[4] = tileNumber & 255;
            attr[5] = tileNumber >> 8;

            // OBJ has no tilemap. Expand duplicate tiles in sprite order.
            for (int t = 0; t < w * h / 64; ++t) {
                const Tile* tile = tiles.at(positions[pos++].tileNumber);
                std::copy_n(tile->pixelsI, 64, next.vram + address);
                address += 64;
            }
        }
    }
    next.registers[0] |= 0x40; // 1D OBJ mapping
    next.registers[1] |= 0x10; // OBJ enable
    data = next;
    return true;
}

void GBASystem::generateBitmapData() {
    const Bitmap* bitmap = scene.getBitmap(0);

    if (!bitmap)
        return;

    const Pixel* pixels = bitmap->exportPixels();

    if (bitmap->width > 240 || bitmap->height > 160) return;
    for (int i = 0; i < bitmap->getPixelCount(); i++) {
        uint16_t color = bgr(pixels[i]);

        int offset = 2 * ((i / bitmap->width) * 240 + i % bitmap->width);
        data.vram[offset] = color & 0xFF;
        data.vram[offset + 1] = color >> 8;
    }

    // Mode 3 and BG2 enabled.
    uint16_t dispcnt = 3 | (1 << 10);

    data.registers[0x00] = dispcnt & 0xFF;
    data.registers[0x01] = dispcnt >> 8;

    // Identity affine matrix.
    data.registers[0x21] = 1; // BG2PA = 0x0100
    data.registers[0x27] = 1; // BG2PD = 0x0100
}