#pragma once
#include "stb_image_write.h"
#include "stb_image.h"
#include "Tiles.h"
#include <iomanip>
#include <vector>

constexpr int CHAR_BASE_BLOCK = 0;
constexpr int SCREEN_BASE_BLOCK = 28;

constexpr uint32_t TILESET_OFFSET = CHAR_BASE_BLOCK * 0x4000;
constexpr uint32_t TILEMAP_OFFSET = SCREEN_BASE_BLOCK * 0x800;

constexpr int TILE_SIZE = 64;


enum SYSTEMSUPPORTED {
	NONE,
	GB,
	GBC,
	GBASYSTEM,
	NDS,
	BOTH
};

enum ROLE {
	NOTHING,
	SPRITE,
	BGHDA,
	WINDOW,
	BITMAP
};



struct Background {
	TileMap tilemap;
	int backgroundNumber;
	bool isActive;
};

struct RawImage {
    std::vector<Pixel> pixels; // Row-major RGBA pixels.
    int width = 0;
    int height = 0;
    int channels = 4;
};

struct GBAOutput {
	uint8_t vram[96 * 1024] = {};
	uint8_t paletteRam[1024] = {};
	uint8_t oam[1024] = {};
	uint8_t registers[0x60] = {};
};



struct LayerConfig {
	bool colorQuantization= true;
	bool indivisualTileFlip = true;
	bool transpart = false;
};

struct SceneConfig {
	bool sharedPalette = false;
	bool sharedTileSet = false;
};

class Layer {
public:
	TileMap map{};
	ROLE role;
	int priority, postion,splitX,splitY;
	bool isActive = false;
	bool isSplit = false;
	bool paletteLoaded = false;
	bool is8bpp = true;
	std::string sourcePath;

private:
	friend class Scene;
	void loadPixels(const Pixel* pixels, int width, int height, const Centroid* palette);
public:
	void reloadLayer(const Centroid* palette = nullptr);
	bool usesTransparency() const;

	void loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority, const Centroid* palette = nullptr);
	void split(int x, int y);
	void updateLayerConfig(LayerConfig newConfig);
	tilePositon* exportTileMap() const;
	int getSpriteCount() const;
private:
	LayerConfig config;
};

class Bitmap {
public:
	int width = 0;
	int height = 0;
	bool isActive = false;

	Pixel* pixels = nullptr;
	int* indexedPixels = nullptr;
	Centroid* palette = nullptr;

	

	Bitmap() = default;
	~Bitmap();

	Bitmap(const Bitmap&) = delete;
	Bitmap& operator=(const Bitmap&) = delete;

	bool loadBitmap(const std::string& path);
private:
	friend class Scene;
	void loadPixels(const Pixel* pixels, int width, int height);
public:
	const Pixel* exportPixels() const;
	int getPixelCount() const;
};


class EncodedTiles;
class EncodedSprites;

class Scene {
public:
	Scene();
	~Scene();
	// Replace the scene with one random background or bitmap and export a reference PNG.
	bool random();
	bool random(int width, int height, bool isBitmap = false);
	bool encodedBackground(const EncodedTiles& tiles);
	// Replace the OBJ layers only. Layer order is OAM order.
	bool encodedSprites(const EncodedSprites& sprites);
	// Add or replace one OBJ layer without changing the background.
	bool randomSprite(int index = 0);
	bool randomSprite(int width, int height, int index = 0);
	SYSTEMSUPPORTED currentSystemSupport;
	void loadLayer(std::string path,ROLE role,bool is8bpp,int layerRefrence,int priority);
	void loadSpriteLayer(std::string path,ROLE role,bool is8bpp,int layerRefrence,int priority);
	bool splitSprite(int layerRefrence,int x, int y);
	Layer exportLayer(int layerRefrence, ROLE role);
	GBAOutput gbaData();
	void updateSceneConfig(SceneConfig newConfig);
	void reloadPalette(ROLE role);

	bool loadBitmap(std::string path, int index);

	const Layer* getLayer(int index, ROLE role) const;
	const Bitmap* getBitmap(int index) const;

	int getLayerCount(ROLE role) const;
	int spriteCapacity() const { return spriteLayerSize; }
private:
	void replaceLayers(Scene& next);
	SceneConfig config;

	Centroid* globalBGPalette = nullptr;
	Centroid* globalSpritePalette = nullptr;
	TileSet globalBGTileSet{};
	TileSet globalSpriteTileSet{};
	Layer* spriteLayers;
	Layer* bgLayers;
	Bitmap* bitmaps;
	int bitmapLayerSize = 10;
	int bgLayerSize, spriteLayerSize;
};



class System {
public:
	virtual ~System() = default;

	virtual bool loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority) = 0;

	virtual bool validateScene() const = 0;

	virtual void generateData() = 0;

	virtual bool loadBitmap(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority) = 0;

	virtual bool loadBackground(
		std::string path, int index
	) = 0;

	virtual bool loadSprite(
		std::string path, int index
	) = 0;


	virtual bool splitSprite(
		int index, int width, int height
	) = 0;

	const Scene& getScene() const {
		return scene;
	}
protected:
	Scene scene;
};

class GBASystem : public System {
public:
	GBASystem();
	// Generate hardware data immediately and save random_NNN.png in the working directory.
	// Tiled: 1..512 per axis. Mode 3: up to 240x160. False on invalid size or write failure.
	bool random();
	bool random(int width, int height, bool isBitmap = false);
	bool encodedBackground(const EncodedTiles& tiles);
	// Replace the OBJ layers only. Layer order is OAM order.
	bool encodedSprites(const EncodedSprites& sprites);
	// Add or replace one OBJ layer without changing the background.
	bool randomSprite(int index = 0);
	bool randomSprite(int width, int height, int index = 0);


	 bool loadBackground(
		std::string path, int index
	) override;

	 bool loadSprite(
		std::string path, int index
	) override;


	 bool splitSprite(
		int index, int width, int height
	) override;
	
	bool loadBitmap(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority) override;
	bool validateScene() const override;
	void generateData() override;
	// Emit 1D 8bpp OBJ data. Copy getData() to customize X, Y and priority.
	bool generateSpriteData();
	const GBAOutput& getData() const;
private:
	GBAOutput data{};
	int modeCheck();
	bool loadLayer(std::string path, ROLE role, bool is8bpp, int layerRefrence, int priority) override;
	bool validSpriteSize(int width, int height) const;
	void generateBitmapData();
	int mode = 0;
	int bgLayerCount = 0;
	int bitMapLayerCount = 0;

};

