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

struct Layer {
	TileMap map;
	ROLE role;
	int priority, postion;
	bool isActive = false;
};

class Scene {
public:
	Scene();
	~Scene();
	SYSTEMSUPPORTED currentSystemSupport;
	void loadLayer(std::string path,ROLE role,bool is8bpp,int layerRefrence,int priority);
	GBAOutput gbaData();
private:
	Layer* spriteLayers;
	Layer* bgLayers;
	int bgLayerSize, spriteLayerSize;
};

Background genBGNopalette(std::string path, bool is8pp, bool genSfiles,int bgNum);

