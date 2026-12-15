

#include "HDXCore.h"

System::System(){
	this->currentSystemSupport = SYSTEMSUPPORTED::NONE;
}

Scene::Scene() {
    this->currentSystemSupport = SYSTEMSUPPORTED::NONE;
    this->bgLayers = new Layer[10]();
    this->bgLayerSize = 10;
    this->spriteLayers = new Layer[10]();
    this->spriteLayerSize = 10;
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
    
}

void Scene::loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){
    if (layerRefrence >= this->bgLayerSize)return;
    Layer* CurrentLayer = &this->bgLayers[layerRefrence];
    if (!CurrentLayer->isActive) CurrentLayer->isActive = true;
    CurrentLayer->role = role;
    CurrentLayer->postion = layerRefrence;// Honestly can't remeber the reason for postion, maybe postion as bg position?
    CurrentLayer->priority = priority;

    CurrentLayer->loadLayer(path,role, is8bpp, layerRefrence, priority);



}

void Scene::loadSpriteLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){

    if (layerRefrence >= this->spriteLayerSize)return;
    Layer* CurrentLayer = &this->spriteLayers[layerRefrence];
    if (!CurrentLayer->isActive) CurrentLayer->isActive = true;
    CurrentLayer->role = role;
    CurrentLayer->postion = layerRefrence;// Honestly can't remeber the reason for postion, maybe postion as bg position?
    CurrentLayer->priority = priority;
    LayerConfig newConfig = { true,false,true };
    CurrentLayer->updateLayerConfig(newConfig);
    CurrentLayer->loadLayer(path, role, is8bpp, layerRefrence, priority);
}

void Scene::splitSprite(int layerRefrence, int x, int y){
    if (layerRefrence >= this->spriteLayerSize)return;
    Layer* CurrentLayer = &this->spriteLayers[layerRefrence];
    if (!CurrentLayer->isActive)return;

    CurrentLayer->split(x, y);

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

GBAOutput System::gbaData(){
    GBAOutput data = {};
    constexpr int paletteSize = 256;

    for (int i = 0; i < paletteSize; i++) {
        uint16_t color = bgr(this->bg[0].tilemap.palette[i].pixel);

        data.paletteRam[i * 2] = color & 0xFF;
        data.paletteRam[i * 2 + 1] = color >> 8;
    }


    for (const Tile& tile : this->bg[0].tilemap.tileset.tiles) {

        uint32_t offset = TILESET_OFFSET + tile.tileId * TILE_SIZE;

        for (int i = 0; i < TILE_SIZE; i++) {
            data.vram[offset + i] =
                static_cast<uint8_t>(tile.pixelsI[i]);
        }
    }

    int tileHeight = this->bg[0].tilemap.height / 8;
    int tileWidth = this->bg[0].tilemap.width / 8;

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

            uint16_t tileNumber =
                this->bg[0].tilemap.positions[y * tileWidth + x].tileNumber;

            data.vram[offset] = tileNumber & 0xFF;
            data.vram[offset + 1] = tileNumber >> 8;
        }
    }
    uint8_t bgSize = (this->bg[0].tilemap.width > 256) | ((this->bg[0].tilemap.height > 256) << 1);

    uint16_t bg0cnt =
        (CHAR_BASE_BLOCK << 2) |
        (1 << 7) |                  // 8bpp
        (SCREEN_BASE_BLOCK << 8) |
        (bgSize << 14);

    data.registers[0x08] = bg0cnt & 0xFF;
    data.registers[0x09] = bg0cnt >> 8;

    uint16_t dispcnt =
        (0 << 0) |  // BG Mode 0
        (1 << 8);   // Enable BG0

    data.registers[0x00] = dispcnt & 0xFF;
    data.registers[0x01] = dispcnt >> 8;


    return data;
}


void Layer::loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){

    int width, height, channels;
    // Load image data into a buffer (unsigned char*)

    size_t pos = path.find_last_of("/\\");
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);

    std::string file = (pos == std::string::npos) ? path : path.substr(pos + 1);
    size_t Dotpos = file.find_last_of(".");
    std::string name = (Dotpos == std::string::npos) ? file : file.substr(0, Dotpos);
    if (data) {
        //Loads an tempory pixel array that makes it easier to handle color quantization
        Pixel* tempArray = rawImageToPixelArray(data, width, height);

        stbi_image_free(data);
        //Running color quantization with k-means and storing the palette
        Centroid* centroids = createCentroids(tempArray, width, height,this->config.transpart);

        //This creates an indexed array linking to the palette address
        int* indexedImage = createIndexedImage(tempArray, width, height, centroids, this->config.transpart);

        delete[] tempArray;
        //Creates the final tilemap
        TileMap map = createTileMap(indexedImage, name, width, height, 4, centroids,this->config.indivisualTileFlip);

        this->map = map;
        std::cout << "Tileset size: " << this->map.tileset.tiles.size() << "\n";
        delete[] indexedImage;

        //delete[] centroids;
        //delete[] map.positions;

        return;
    }
    else {
        // Handle error
        std::cout << "Didn't load png\n";
        exit(1);
    }
}

void Layer::split(int x, int y){
    isSplit = true;
    splitX = x;
    splitY = y;



}

void Layer::updateLayerConfig(LayerConfig newConfig){
    this->config = newConfig;
}

tilePositon* Layer::exportTileMap() {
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

int Layer::getSpriteCount(){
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
