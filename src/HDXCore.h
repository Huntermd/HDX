#pragma once
#include "stb_image_write.h"
#include "stb_image.h"
#include "Tiles.h"
#include <iomanip>

constexpr int CHAR_BASE_BLOCK = 0;
constexpr int SCREEN_BASE_BLOCK = 28;

constexpr uint32_t TILESET_OFFSET = CHAR_BASE_BLOCK * 0x4000;
constexpr uint32_t TILEMAP_OFFSET = SCREEN_BASE_BLOCK * 0x800;

constexpr int TILE_SIZE = 64;


enum SYSTEMSUPPORTED {
	NONE,
	GB,
	GBC,
	GBA,
	NDS,
	BOTH
};

enum ROLE {
	NOTHING,
	SPRITE,
	BG,
	WINDOW
};



struct Background {
	TileMap tilemap;
	int backgroundNumber;
	bool isActive;
};

struct GBAOutput {
	uint8_t vram[96 * 1024] = {};
	uint8_t paletteRam[1024] = {};
	uint8_t oam[1024] = {};
	uint8_t registers[0x60] = {};
};

class System {
public:
	System();
	SYSTEMSUPPORTED currentSystemSupport;
	Background bg[4];
	GBAOutput gbaData();
	
};

struct LayerConfig {
	bool colorQuantization= true;
	bool indivisualTileFlip = true;
	bool transpart = false;
};

class Layer {
public:
	TileMap map;
	ROLE role;
	int priority, postion,splitX,splitY;
	bool isActive = false;
	bool isSplit = false;

	void loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority);
	void split(int x, int y);
	void updateLayerConfig(LayerConfig newConfig);
	tilePositon* exportTileMap();
	int getSpriteCount();
private:
	LayerConfig config;
};

class Bitmap {
public:
	int width, height;

	Pixel* pixels = nullptr;
	int* indexedPixels = nullptr;
	Centroid* palette = nullptr;

	bool isIndexed = false;

	Bitmap() = default;
	~Bitmap();

	Bitmap(const Bitmap&) = delete;
	Bitmap& operator=(const Bitmap&) = delete;

	bool loadBitmap(const std::string& path);
	const Pixel* exportPixels() const;
	int getPixelCount() const;
};


class Scene {
public:
	Scene();
	~Scene();
	SYSTEMSUPPORTED currentSystemSupport;
	void loadLayer(std::string path,ROLE role,bool is8bpp,int layerRefrence,int priority);
	void loadSpriteLayer(std::string path,ROLE role,bool is8bpp,int layerRefrence,int priority);
	void splitSprite(int layerRefrence,int x, int y);
	Layer exportLayer(int layerRefrence, ROLE role);
	GBAOutput gbaData();
private:
	Layer* spriteLayers;
	Layer* bgLayers;
	int bgLayerSize, spriteLayerSize;
};



