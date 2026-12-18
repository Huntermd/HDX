#pragma once
#include <cstdint>
#include <new>
#include <iostream>
#include <unordered_set>
#include <string>
#include <fstream>
#define initalTileAmount 1024

struct Pixel {
	uint8_t R, G, B;
	uint8_t A = 255;
};

struct Centroid {
	Pixel pixel;
	double averageR,averageG,averageB,averageDistance;
	int amountOfPixels = 0;
	bool isFinished = false;
};


struct Tile {
	Pixel pixels[8 * 8] = { 0 };
	int pixelsI[8 * 8] = { 0 };
	std::unordered_set<uint16_t> palette;
	std::string Name;
	int pixelIndex = 0;
	int tileId, paletteAmount;

	bool operator==(const Tile& other) const {
		for (int i = 0; i < 64; i++) {
			if (pixelsI[i] != other.pixelsI[i])
			{
				return false;
			}
		}

		return true;
	}

	
};
struct TileHash {
	std::size_t operator()(const Tile& tile) const
	{
		std::size_t hash = 0;

		for (int i = 0; i < 64; i++){
			hash ^= tile.pixelsI[i] + 0x9e3779b9 +
				(hash << 6) + (hash >> 2);
		}

		return hash;
	}
};


struct TileSet {
	std::unordered_set<Tile,TileHash> tiles;
	std::string Name;
	int tilesAmount;
	
};

struct tilePositon {
	uint16_t tileNumber;
	bool hflip, vflip;
};

struct TileMap {
	TileSet tileset;
	tilePositon* positions;
	Centroid* palette;
	std::string Name;
	int width, height,channel,nextTileId;
	

};

void initMap(TileMap* map, std::string name, int width, int height, int channel, const Centroid* centroids);
Pixel* rawImageToPixelArray(const unsigned char* data, int width, int height);
Centroid* createCentroids(const Pixel* pixels, int width, int height, bool transparency);
int* createIndexedImage(const Pixel* pixels, int width, int height, const Centroid* centroids, bool transparency);
TileMap createTileMap(
	const int* indexedImage,
	const std::string& name,
	int width,
	int height,
	int channels, const Centroid* centroids,bool flip, TileSet* globalTileSet = nullptr);
uint8_t* TileSetToImageBuffer(
	const TileSet& tileSet,
	int tilesPerRow,
	int channels,
	int& outWidth,
	int& outHeight,
	Centroid* palette);
uint16_t bgr(Pixel rgb);
double euclideanDistance3D(Pixel p1, Pixel p2);
std::ofstream openBasicGraphF(std::string name);
bool checkTile(std::unordered_set<Tile, TileHash>::const_iterator& it, bool* hflip, bool* vflip, const std::unordered_set<Tile, TileHash>& tiles, const Tile& newTile, bool flip);
Tile applyHflip(const Tile& tile);
Tile applyVflip(const Tile& tile);
