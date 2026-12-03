#pragma once
#include "UI.h"
#include "Vec2D.h"
#include "Sprite.h"
#include "Atlas.h"

class Scene;

class Map : public UI
{
protected:
	Sprite frame;

	// representing the cached map textures for each zoomLevel
	static vector<vector<Atlas*>> cachedTileAtlases;	// 2D array of Atlas pointers for each tile type
	static vector<vector<Sprite*>> cachedIcons;

	static const int pixelperTile;
	static const int tileperChunk;
	static const int groundChunkIndices[13][2];	// chunk index range of groundDC per zoomLevel: y in [0, [0]), x in [0, [1])
	static const int groundChunkPixels[13][5];
	static const float maxZoomScale;
	static const int maxZoomLevel;
	static const int minZoomLevel;

	static const Scene* scene;

	int zoomLevel;
	int bakeLevelOffset;
	Transform drawTransformer;
	bool isIconDirty;

	// cached DC
	POINT groundDCSize;	// size of groundDC and iconDC: the largest chunk area at the levels this map bakes at
	RECT groundRange;	// chunks held in groundDC, [left, right) * [top, bottom) in chunk numbers
	POINT groundPivot;	// slot the first chunk of groundRange sits in: DrawGround draws from here to the end, then from 0 back to here
	static POINT maxChunkCounts;	// chunks the world is cut into, set by Refresh

	HDC groundDC;
	HDC iconDC;
	HDC frameDC;
	HDC drawDC;

protected:
	void InitBoards();

	void OnOpen() override;
	
	void PrepareIcons();
	void BakeChunk(POINT chunk);
	void BakeFrame();
	void DrawGround(HDC targetDC, RECT area);
	void DrawIcons(HDC targetDC, RECT area);

public:
	Map();
	~Map();

	virtual void update();
	virtual void render(HDC hdc);

	void Execute(const InputContext& ctx) override;
	void Refresh() override;
	void Resize() override;

	void ResizeGroundRange();
	void RollChunk(Vec2D delta);
};