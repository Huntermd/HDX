#include "Tiles.h"
#include <cstring>
#include <vector>
#include <cmath>
#include <cfloat>
#include <cstdio>
#include <cstdlib>

void initMap(TileMap* map, std::string name, int width, int height, int channel, const Centroid* centroids){
	std::string tileSetName = name + "_TileSet";
	map->tileset.Name = tileSetName;
	map->Name = name;
	map->height = height;
	map->width = width;
	map->channel = channel;
	map->nextTileId = 0;
	map->tileset.tilesAmount = 0;
    constexpr int CENTROID_COUNT = 256;

    map->palette = new Centroid[CENTROID_COUNT];

    memcpy(
        map->palette,
        centroids,
        CENTROID_COUNT * sizeof(Centroid)
    );
    int tileWidth = width / 8;
    int tileHeight = height / 8;

	try {
		map->positions = new tilePositon[tileWidth*tileHeight]();
	}
	catch (const std::bad_alloc& e) {
		std::cerr << "File failed to allocate memory" << "\n";
		exit(1);
	}
}

Pixel* rawImageToPixelArray(const unsigned char* data, int width, int height) {
    constexpr int CHANNELS = 4;
    int imageArraySize = width * height * CHANNELS;
    Pixel* pixelArray = new Pixel[width * height];

    

    for (int i = 0, j = 0; i < imageArraySize; i += CHANNELS, j++) {
        pixelArray[j] = Pixel{ data[i], data[i + 1], data[i + 2],data[i+3]};

      
    }

    

    return pixelArray;
}

Centroid* createCentroids(const Pixel* pixels, int width, int height, bool transparency) {
    int startIndex = transparency ? 1 : 0;
    constexpr int CENTROID_COUNT = 256;
    constexpr int MAX_ITERATIONS = 1;// These are temp values and should be adjusted in pratice
    int pixelCount = width * height;
    Centroid* centroids = new Centroid[CENTROID_COUNT]{};

   

    if (transparency) {
        centroids[0].pixel = Pixel{ 0, 0, 0, 0 };
    }

    // Initialize centroids randomly.
    std::vector<int> validPixels;

    for (int i = 0; i < pixelCount; i++) {
        if (!transparency || pixels[i].A != 0)
            validPixels.push_back(i);
    }

    if (validPixels.empty())
        return centroids;

    for (int i = startIndex; i < CENTROID_COUNT; i++) {
        centroids[i].pixel =
            pixels[validPixels[rand() % validPixels.size()]];
    }

    for (int iteration = 0; iteration < MAX_ITERATIONS; iteration++) {
        // Clear accumulators.
        for (int i = startIndex; i < CENTROID_COUNT; i++) {
            centroids[i].averageR = 0;
            centroids[i].averageG = 0;
            centroids[i].averageB = 0;
            centroids[i].averageDistance = 0;
            centroids[i].amountOfPixels = 0;
        }

        // Assign each pixel to its nearest centroid.
        for (int i = 0; i < pixelCount; i++) {
            Pixel p = pixels[i];
            if (transparency && p.A == 0)
                continue;

            double bestDistance = DBL_MAX;
            int bestCentroid = 0;

            for (int j = startIndex; j < CENTROID_COUNT; j++) {
                double distance = euclideanDistance3D(centroids[j].pixel, p);

                if (distance < bestDistance) {
                    bestDistance = distance;
                    bestCentroid = j;
                }
            }

            centroids[bestCentroid].averageR += p.R;
            centroids[bestCentroid].averageG += p.G;
            centroids[bestCentroid].averageB += p.B;
            centroids[bestCentroid].averageDistance += bestDistance;
            centroids[bestCentroid].amountOfPixels++;
        }

        bool converged = true;

        // Recompute centroids.
        for (int i = startIndex; i < CENTROID_COUNT; i++) {
            if (centroids[i].amountOfPixels == 0)
                continue;

            Pixel oldPixel = centroids[i].pixel;
            centroids[i].pixel.R = centroids[i].averageR / centroids[i].amountOfPixels;
            centroids[i].pixel.G = centroids[i].averageG / centroids[i].amountOfPixels;
            centroids[i].pixel.B = centroids[i].averageB / centroids[i].amountOfPixels;
            centroids[i].averageDistance /= centroids[i].amountOfPixels;

            if (euclideanDistance3D(oldPixel, centroids[i].pixel) > 1.0)
                converged = false;
        }

        printf("Iteration %d\n", iteration);

        if (converged) {
            printf("Converged.\n");
            break;
        }
    }

    return centroids;
}

int* createIndexedImage(
    const Pixel* pixels,
    int width,
    int height,
    const Centroid* centroids, bool transparency)
{
    int startIndex = transparency ? 1 : 0;
    constexpr int CENTROID_COUNT = 256;
    int pixelCount = width * height;
    int* indexedImage = new int[pixelCount];

    for (int i = 0; i < pixelCount; i++) {
        Pixel pixel = pixels[i];
        if (transparency && pixel.A == 0) {
            indexedImage[i] = 0;
            continue;
        }
        double bestDistance = DBL_MAX;
        int bestCentroid = 0;

        for (int j = startIndex; j < CENTROID_COUNT; j++) {
            double distance = euclideanDistance3D(centroids[j].pixel, pixel);

            if (distance < bestDistance) {
                bestDistance = distance;
                bestCentroid = j;
            }
        }

        indexedImage[i] = bestCentroid;
    }

    return indexedImage;
}

TileMap createTileMap(
    const int* indexedImage,
    const std::string& name,
    int width,
    int height,
    int channels, const Centroid* centroids, bool flip, TileSet* globalTileSet)
{
    TileMap map;
    initMap(&map, name, width, height, channels,centroids);

    TileSet& activeTileSet = globalTileSet
        ? *globalTileSet
        : map.tileset;

    int nextTileId = activeTileSet.tilesAmount;

    /*
    Pixels are 8x8 , so we need to increment and parse via 8s
 
    */

    for (int tileY = 0; tileY < height; tileY += 8) {
        for (int tileX = 0; tileX < width; tileX += 8) {
            // We create a new tile at each position
            Tile newTile{};
            newTile.pixelIndex = 0;

            for (int py = 0; py < 8; py++) {
                for (int px = 0; px < 8; px++) {
                    int imageX = tileX + px;
                    int imageY = tileY + py;
                    int index = imageY * width + imageX;// Indexing since its a flat array :/
                    newTile.pixelsI[newTile.pixelIndex++] = indexedImage[index];
                }
            }
            //This was an idea for poteinally indexing or give the user the ability to interact with a given tile
            newTile.Name = "Tile_" + std::to_string(map.nextTileId);
            newTile.tileId = map.nextTileId;// Just to determine and preserve the order of the tiles
            decltype(map.tileset.tiles)::const_iterator it = map.tileset.tiles.find(newTile); // to help us determine if the tileset contains the tile
            bool hflip,vflip;
            
            /*
            I think around this area we could handle the flipping
            So for postions we could just create a new struct to handle tileNumber and flags for flips
            */
            if (checkTile(it,&hflip,&vflip,map.tileset.tiles,newTile,flip)) {
                //If it doesn't contain said tile we just start add it into the tileset
                uint16_t tileNumber = newTile.tileId;
                map.positions[(tileY / 8) * (width / 8) + (tileX / 8)] = { tileNumber,hflip,vflip };
                map.nextTileId++;
                map.tileset.tiles.insert(newTile);
                map.tileset.tilesAmount++;
            }
            else {
                uint16_t tileNumber = it->tileId;
                map.positions[(tileY / 8) * (width / 8) + (tileX / 8)] = { tileNumber,hflip,vflip };
            }
        }
    }

    return map;
}



uint8_t* TileSetToImageBuffer(
    const TileSet& tileSet,
    int tilesPerRow,
    int channels,
    int& outWidth,
    int& outHeight,
    Centroid* palette)
{
    constexpr int TILE_SIZE = 8;

    int tileCount =
        static_cast<int>(tileSet.tiles.size());

    int rows =
        (tileCount + tilesPerRow - 1)
        / tilesPerRow;

    outWidth = tilesPerRow * TILE_SIZE;
    outHeight = rows * TILE_SIZE;

    int bufferSize =
        outWidth * outHeight * channels;

    uint8_t* image =
        new uint8_t[bufferSize];

    memset(image, 0, bufferSize);

    int tileIndex = 0;

    for (const Tile& tile : tileSet.tiles)
    {
        int tileX = tile.tileId % tilesPerRow;
        int tileY = tile.tileId / tilesPerRow;

        int baseX =
            tileX * TILE_SIZE;

        int baseY =
            tileY * TILE_SIZE;

        for (int y = 0; y < TILE_SIZE; y++)
        {
            for (int x = 0; x < TILE_SIZE; x++)
            {
                int localIndex =
                    y * TILE_SIZE + x;

                const Pixel& pixel =
                    palette[tile.pixelsI[localIndex]].pixel;

                int imageX =
                    baseX + x;

                int imageY =
                    baseY + y;

                int imageIndex =
                    ((imageY * outWidth)
                        + imageX)
                    * channels;

                image[imageIndex + 0] =
                    pixel.R;

                image[imageIndex + 1] =
                    pixel.G;

                image[imageIndex + 2] =
                    pixel.B;

                if (channels == 4)
                {
                    image[imageIndex + 3] =
                        tile.pixelsI[localIndex] == 0 ? 0 : 255;
                }
            }
        }

        tileIndex++;
    }

    return image;
}

uint16_t bgr(Pixel rgb) {
    return ((rgb.B >> 3) << 10) |
        ((rgb.G >> 3) << 5) |
        (rgb.R >> 3);
}

double euclideanDistance3D(Pixel p1, Pixel p2) {
    double r2 = std::pow((int)p1.R - (int)p2.R, 2);
    double g2 = std::pow((int)p1.G - (int)p2.G, 2);
    double b2 = std::pow((int)p1.B - (int)p2.B, 2);

    return std::sqrt(r2 + g2 + b2);
}

std::ofstream openBasicGraphF(std::string name){
    std::string fileName = name + ".s";
    std::ofstream file(fileName);
    if(!file.is_open()){
        std::cerr << "Error opening file\n";
        exit(1);
    }

    file << "   .section .rodata\n";
    file << "   .align 2\n";
    return file;
}

bool checkTile(std::unordered_set<Tile, TileHash>::const_iterator& it,bool* hflip,bool* vflip,const std::unordered_set<Tile, TileHash>& tiles,const Tile& newTile, bool flip)
{
    *hflip = false;
    *vflip = false;

    // Exact duplicate already exists.
    if (it != tiles.end())
        return false;

    if (!flip)return true;

    // Check horizontal flip.
    Tile hflipped = applyHflip(newTile);
    auto hf = tiles.find(hflipped);

    if (hf != tiles.end()) {
        *hflip = true;
        it = hf;
        return false;
    }

    // Check vertical flip.
    Tile vflipped = applyVflip(newTile);
    auto vf = tiles.find(vflipped);

    if (vf != tiles.end()) {
        *vflip = true;
        it = vf;
        return false;
    }

    // Check horizontal and vertical flip.
    Tile vhflipped = applyHflip(vflipped);
    auto vhf = tiles.find(vhflipped);

    if (vhf != tiles.end()) {
        *hflip = true;
        *vflip = true;
        it = vhf;
        return false;
    }

    // No matching tile exists.
    return true;
}
Tile applyHflip(const Tile& tile){
    Tile tempTile = tile;
    for (int i = 0; i < 8; i++){
        for (int j = 7,k = 0; j >= 0 && k < 8; j--,k++){
            tempTile.pixels[i*8+k] = tile.pixels[i*8+j];
            tempTile.pixelsI[i * 8 + k] = tile.pixelsI[i * 8 + j];
        }




    }
    return tempTile;
}

Tile applyVflip(const Tile& tile){
    Tile tempTile = tile;

    for (int i = 0, j = 7; i < 8&& j >=0; i++,j--){
        for (int k = 0; k < 8;k++) {
            tempTile.pixels[j*8+k] = tile.pixels[i*8+k];
            tempTile.pixelsI[j * 8 + k] = tile.pixelsI[i*8+k];
        }
    }


    return tempTile;
}


