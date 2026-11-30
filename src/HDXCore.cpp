

#include "HDXCore.h"

System::System(){
	this->currentSystemSupport = SYSTEMSUPPORTED::NONE;
}

Scene::Scene() {
    this->currentSystemSupport = SYSTEMSUPPORTED::NONE;
    this->bgLayers = new Layer[10]();
    this->bgLayerSize = 10;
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
    
}

void Scene::loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority){
    if (layerRefrence >= this->bgLayerSize)return;
    Layer* CurrentLayer = &this->bgLayers[layerRefrence];
    if (!CurrentLayer->isActive) CurrentLayer->isActive = true;
    CurrentLayer->role = role;
    CurrentLayer->postion = layerRefrence;// Honestly can't remeber the reason for postion, maybe postion as bg position?
    CurrentLayer->priority = priority; 



    int width, height, channels;
    // Load image data into a buffer (unsigned char*)

    size_t pos = path.find_last_of("/\\");
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 3);

    std::string file = (pos == std::string::npos) ? path : path.substr(pos + 1);
    size_t Dotpos = file.find_last_of(".");
    std::string name = (Dotpos == std::string::npos) ? file : file.substr(0, Dotpos);
    if (data) {
        //Loads an tempory pixel array that makes it easier to handle color quantization
        Pixel* tempArray = rawImageToPixelArray(data, width, height);

        stbi_image_free(data);
        //Running color quantization with k-means and storing the palette
        Centroid* centroids = createCentroids(tempArray, width, height);
        
        //This creates an indexed array linking to the palette address
        int* indexedImage = createIndexedImage(tempArray, width, height, centroids);
        
        delete[] tempArray;
        //Creates the final tilemap
        TileMap map = createTileMap(indexedImage, name, width, height, 3, centroids);
        
        CurrentLayer->map = map;
        std::cout << "Tileset size: " << CurrentLayer->map.tileset.tiles.size() << "\n";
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


Background genBGNopalette(std::string path, bool is8pp, bool genSfiles, int bgNum){

    int width, height, channels;
    // Load image data into a buffer (unsigned char*)
    
    size_t pos = path.find_last_of("/\\");
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 3);

    std::string file = (pos == std::string::npos) ? path : path.substr(pos + 1);
    size_t Dotpos = file.find_last_of(".");
    std::string name = (Dotpos == std::string::npos) ? file : file.substr(0, Dotpos);
    if (data) {
        Pixel* tempArray = rawImageToPixelArray(data, width, height);

        stbi_image_free(data);

        Centroid* centroids = createCentroids(tempArray, width, height);

        //delete[] tempArray;

        // Output palette

         /*
         * for (int i = 0; i < 256; i++) {

            Pixel p = centroids[i].pixel;

            uint16_t finalColor = bgr(p);

            printf("%04X\n", finalColor);
        }
         */

        int* indexedImage = createIndexedImage(tempArray, width, height, centroids);

        delete[] tempArray;
        TileMap map = createTileMap(indexedImage, name, width, height, 3, centroids);

        if (genSfiles) {
            int outWidth;
            int outHeight;


            uint8_t* image = TileSetToImageBuffer(map.tileset, 16, 3, outWidth, outHeight, centroids);
            std::string temp = map.tileset.Name + ".png";
            stbi_write_png(
                temp.c_str(),
                outWidth,
                outHeight,
                3,
                image,
                outWidth * 3
            );

            std::ofstream outputFile = openBasicGraphF(map.Name);

            std::string tilesName = map.Name + "Tiles";
            outputFile << " .global " << tilesName << std::endl;
            outputFile << " .hidden " << tilesName << std::endl;
            outputFile << tilesName << ":" << std::endl;
            int tileCount = static_cast<int>(map.tileset.tiles.size());
            for (int currentTileId = 0; currentTileId < tileCount; currentTileId++) {

                for (const Tile& tile : map.tileset.tiles) {
                    if (tile.tileId != currentTileId)continue;
                    for (int row = 0; row < 64; row += 32) {
                        outputFile << " .word ";

                        for (int word = 0; word < 32; word += 4) {
                            uint32_t base = 0;

                            for (int byte = 0; byte < 4; byte++) {
                                base |= (uint32_t)tile.pixelsI[row + word + byte]
                                    << (byte * 8);
                            }

                            if (word != 0)
                                outputFile << ",";

                            outputFile << "0x"
                                << std::hex
                                << std::uppercase
                                << std::setw(8)
                                << std::setfill('0')
                                << base;
                        }

                        outputFile << '\n';


                    }
                }
            }

            outputFile << "\n";


            outputFile << "   .section .rodata\n";
            outputFile << "   .align 2\n";
            std::string mapName = map.Name + "Map";
            int tileHeight = height / 8;
            int tileWidth = width / 8;
            outputFile << " .global " << mapName << std::endl;
            outputFile << " .hidden " << mapName << std::endl;
            outputFile << mapName << ":" << std::endl;

            for (int y = 0; y < tileHeight; y++) {
                for (int x = 0; x < tileWidth; x += 8) {
                    outputFile << "   .hword ";
                    for (int j = 0; j < 8; j++) {
                        if (j != 0) {
                            outputFile << ",";
                        }
                        uint16_t tileNumber = map.positions[y * tileWidth + x + j].tileNumber;
                        outputFile << "0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << tileNumber;


                    }
                    outputFile << "\n";
                }
            }
            outputFile << "\n";
            std::string paletteName = map.Name + "Palette";
            outputFile << " .global " << paletteName << std::endl;
            outputFile << " .hidden " << paletteName << std::endl;
            outputFile << paletteName << ":" << std::endl;

            int paletteSize = 256;
            for (int paletteIndex = 0; paletteIndex < paletteSize; paletteIndex += 8) {
                outputFile << "   .hword ";
                for (int offset = 0; offset < 8; offset++) {
                    if (offset != 0) {
                        outputFile << ",";
                    }
                    uint16_t color = bgr(centroids[paletteIndex + offset].pixel);
                    outputFile << "0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << color;
                }
                outputFile << "\n";
            }


            outputFile.close();
            std::cout << "File written\n";
            delete[] image;
        }

        
        delete[] indexedImage;
        delete[] centroids;
        delete[] map.positions;

        return { map, bgNum };
    }
    else {
        // Handle error
        std::cout << "Didn't load png\n";
    }
    
    
    
    
    return Background();
}

