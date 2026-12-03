#include "pch.h"
#include "Map.h"
#include "Core.h"
#include "SceneMgr.h"
#include "Scene.h"
#include "World.h"
#include "ResourceMgr.h"
#include "Texture.h"
#include "EnumString.h"
#include "PathMgr.h"
#include "CameraMgr.h"
#include "InputMgr.h"
#include "Monster.h"
#include "UIMgr.h"

const int Map::pixelperTile = 16;	// 16*16pixels per tile, use 256*256 pixel image slices for each tile type
const int Map::tileperChunk = 4;	// 4*4 tiles per chunk

const int Map::groundChunkIndices[13][2] =
{
	{ 8, 11 },		
	{ 12, 16 },		
	{ 12, 18 },		
	{ 16, 28 },		
	{ 20, 33 },		
	{ 28, 48 },		
	{ 37, 63 },		
	{ 52, 88 },		
	{ 71, 123 },	
	{ 100, 176 },	
	{ 138, 243 },	
	{ 196, 344 },	
	{ 273, 483 },	
};

const int Map::groundChunkPixels[13][5] =
{
	{ 0, 256, 512, 768, 1024 },
	{ 0, 181, 362, 543, 724 },
	{ 0, 128, 256, 384, 512 },
	{ 0, 91, 181, 272, 362 },
	{ 0, 64, 128, 192, 256 },
	{ 0, 45, 91, 136, 181 },
	{ 0, 32, 64, 96, 128 },
	{ 0, 23, 45, 68, 91 },
	{ 0, 16, 32, 48, 64 },
	{ 0, 11, 23, 34, 45 },
	{ 0, 8, 16, 24, 32 },
	{ 0, 6, 11, 17, 23 },
	{ 0, 4, 8, 12, 16 },
};

const float Map::maxZoomScale = 4.f;
const int Map::maxZoomLevel = (int)roundf(2.f * log2f(maxZoomScale));
const int Map::minZoomLevel = (int)roundf(-2.f * log2f((float)pixelperTile));

vector<vector<Atlas*>> Map::cachedTileAtlases(maxZoomLevel - minZoomLevel + 1, vector<Atlas*>((UINT)TileType::END, nullptr));
vector<vector<Sprite*>> Map::cachedIcons(maxZoomLevel - minZoomLevel + 1, vector<Sprite*>((UINT)MonsterType::END + 1 /*Player*/, nullptr));
POINT Map::maxChunkCounts = { 0, 0 };
const Scene* Map::scene = nullptr;

Map::Map()
	: UI(L"Map")
	, zoomLevel(0)
	, bakeLevelOffset(0)
	, isIconDirty(false)
	, groundDCSize({ 0, 0 })
	, groundRange({ 0, 0, 0, 0 })
	, groundPivot({ 0, 0 })
	, groundDC(nullptr)
	, iconDC(nullptr)
	, frameDC(nullptr)
	, drawDC(nullptr)
{
	wstring framePath = PathMgr::GetInst()->GetContentPath();
	framePath += L"\\Textures\\UI\\Map\\Frame\\Map_Frame_000.png";
	frame.SetTexture(ResourceMgr::GetInst()->LoadTexture(L"Map_Frame_000.png", framePath));
	frame.GetTransform().parent = &transform;

	drawTransformer.parent = &transform;
	
	InitBoards();
}

Map::~Map()
{
	for (size_t index = 0; index < cachedTileAtlases.size(); ++index)
	{
		Safe_Delete_Vec<Atlas*>(cachedTileAtlases[index]);
		Safe_Delete_Vec<Sprite*>(cachedIcons[index]);
	}

	if (groundDC != nullptr)
	{
		HBITMAP groundBitmap = (HBITMAP)GetCurrentObject(groundDC, OBJ_BITMAP);
		DeleteDC(groundDC);
		DeleteObject(groundBitmap);
	}

	if (iconDC != nullptr)
	{
		HBITMAP iconBitmap = (HBITMAP)GetCurrentObject(iconDC, OBJ_BITMAP);
		DeleteDC(iconDC);
		DeleteObject(iconBitmap);
	}

	if (frameDC != nullptr)
	{
		HBITMAP frameBitmap = (HBITMAP)GetCurrentObject(frameDC, OBJ_BITMAP);
		DeleteDC(frameDC);
		DeleteObject(frameBitmap);
	}

	if (drawDC != nullptr)
	{
		HBITMAP drawBitmap = (HBITMAP)GetCurrentObject(drawDC, OBJ_BITMAP);
		DeleteDC(drawDC);
		DeleteObject(drawBitmap);
	}
}

void Map::InitBoards()
{
	// the largest chunk area the chunk table needs at the levels this map bakes at
	groundDCSize = { 0, 0 };
	for (int levelIndex = 0; levelIndex <= maxZoomLevel - minZoomLevel; ++levelIndex)
	{
		const int bakeLevelIndex = levelIndex - bakeLevelOffset;
		if (bakeLevelIndex < 0 || bakeLevelIndex > maxZoomLevel - minZoomLevel)
		{
			continue;
		}

		const int* chunkPixelOffsets = groundChunkPixels[bakeLevelIndex];
		groundDCSize.x = max(groundDCSize.x, (LONG)(groundChunkIndices[levelIndex][1] / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundChunkIndices[levelIndex][1] % 4]));
		groundDCSize.y = max(groundDCSize.y, (LONG)(groundChunkIndices[levelIndex][0] / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundChunkIndices[levelIndex][0] % 4]));
	}

	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	info.bmiHeader.biWidth = groundDCSize.x;
	info.bmiHeader.biHeight = -groundDCSize.y;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;

	void* pixels = nullptr;

	HBITMAP groundBitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
	if (groundBitmap == nullptr)
	{
		return;
	}

	if (groundDC == nullptr)
	{
		groundDC = CreateCompatibleDC(nullptr);
	}
	DeleteObject(SelectObject(groundDC, groundBitmap));

	// the icons get a bitmap of the same size, so they sit on the ground one to one
	HBITMAP iconBitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
	if (iconBitmap == nullptr)
	{
		return;
	}

	if (iconDC == nullptr)
	{
		iconDC = CreateCompatibleDC(nullptr);
	}
	DeleteObject(SelectObject(iconDC, iconBitmap));

	// the composing board: the view section at this map's own scale, drawn on around its center as the main DC is
	const Vec2D canvasResolution = UIMgr::GetInst()->GetCanvasResolution();
	info.bmiHeader.biWidth = (LONG)roundf(canvasResolution.x * transform.scale.x);
	info.bmiHeader.biHeight = -(LONG)roundf(canvasResolution.y * transform.scale.y);

	HBITMAP drawBitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
	if (drawBitmap == nullptr)
	{
		return;
	}

	if (drawDC == nullptr)
	{
		drawDC = CreateCompatibleDC(nullptr);
	}
	DeleteObject(SelectObject(drawDC, drawBitmap));
	SetViewportOrgEx(drawDC, info.bmiHeader.biWidth / 2, -info.bmiHeader.biHeight / 2, nullptr);
}

void Map::OnOpen()
{
	// set player's location to Map Center
	// this is not a delta, need to calculate diff lookAt to prev CenterPosition
	Vec2D lookAt = CameraMgr::GetInst()->GetLookAt();

	const int* chunkPixelOffsets = groundChunkPixels[maxZoomLevel - zoomLevel - bakeLevelOffset];

	Vec2D tileCoordinate(lookAt.x / TILESIZE + 0.5f, lookAt.y / TILESIZE + 0.5f);
	POINT lookAtChunk = { (LONG)floorf(tileCoordinate.x / tileperChunk), (LONG)floorf(tileCoordinate.y / tileperChunk) };

	Vec2D delta(
		((groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]
			+ groundRange.right / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.right % 4]) * 0.5f
			- (lookAtChunk.x / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[lookAtChunk.x % 4]
				+ (tileCoordinate.x / tileperChunk - lookAtChunk.x) * (chunkPixelOffsets[lookAtChunk.x % 4 + 1] - chunkPixelOffsets[lookAtChunk.x % 4])))
		* drawTransformer.scale.x / drawTransformer.scale.y - drawTransformer.position.x,
		(groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4]
			+ groundRange.bottom / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.bottom % 4]) * 0.5f
		- (lookAtChunk.y / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[lookAtChunk.y % 4]
			+ (tileCoordinate.y / tileperChunk - lookAtChunk.y) * (chunkPixelOffsets[lookAtChunk.y % 4 + 1] - chunkPixelOffsets[lookAtChunk.y % 4]))
		- drawTransformer.position.y);

	RollChunk(delta);

	// the objects moved while the map was closed, so the icons are baked again even if the range does not roll
	isIconDirty = true;
}

void Map::PrepareIcons()
{
	if (IsRectEmpty(&groundRange))
	{
		return;
	}

	const int levelIndex = maxZoomLevel - zoomLevel;
	const int bakeLevelIndex = levelIndex - bakeLevelOffset;
	const int* chunkPixelOffsets = groundChunkPixels[bakeLevelIndex];

	const POINT groundPixelSize = {
		(groundRange.right - groundRange.left) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.right - groundRange.left) % 4],
		(groundRange.bottom - groundRange.top) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.bottom - groundRange.top) % 4]
	};

	// the ground's area in iconDC: the same place the ground takes in groundDC, but in order from the first chunk of groundRange
	const RECT iconGround = {
		groundDCSize.x / 2 - groundPixelSize.x / 2, groundDCSize.y / 2 - groundPixelSize.y / 2,
		groundDCSize.x / 2 - groundPixelSize.x / 2 + groundPixelSize.x, groundDCSize.y / 2 - groundPixelSize.y / 2 + groundPixelSize.y
	};

	// wipe the area: black for GDI is 0 in all four bytes, which is transparent for the blend
	PatBlt(iconDC, iconGround.left, iconGround.top, iconGround.right - iconGround.left, iconGround.bottom - iconGround.top, BLACKNESS);
	GdiFlush();

	// the pixels of iconDC, wrapped the way BakeFrame wraps its bitmap: GDI+ draws on them with alpha
	DIBSECTION iconSection = {};
	GetObject(GetCurrentObject(iconDC, OBJ_BITMAP), sizeof(DIBSECTION), &iconSection);
	Bitmap iconLayer(iconSection.dsBm.bmWidth, iconSection.dsBm.bmHeight, iconSection.dsBm.bmWidthBytes, PixelFormat32bppPARGB, (BYTE*)iconSection.dsBm.bmBits);
	Graphics graphics(&iconLayer);

	// where tile (0, 0) of the world lands in iconDC: the first chunk of groundRange sits at the left top of the area
	const POINT worldPixel = {
		iconGround.left - (groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]),
		iconGround.top - (groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4])
	};

	// the icon of each type at this level, drawn one to one as it is cached
	Image* iconImages[(UINT)MonsterType::END + 1 /*Player*/] = {};
	POINT iconSizes[(UINT)MonsterType::END + 1 /*Player*/] = {};
	for (UINT iconType = 0; iconType <= (UINT)MonsterType::END; ++iconType)
	{
		Sprite* icon = cachedIcons[bakeLevelIndex][iconType];
		if (icon == nullptr)
		{
			continue;
		}

		iconImages[iconType] = icon->GetTexture()->GetImage();
		iconSizes[iconType] = { (LONG)iconImages[iconType]->GetWidth(), (LONG)iconImages[iconType]->GetHeight() };
	}

	// one pass in order, the player last, on top of the monsters
	const ObjType iconGroups[] = { ObjType::Monster, ObjType::Player };
	for (ObjType group : iconGroups)
	{
		for (Object* object : scene->GetObjectGroup(group))
		{
			const UINT iconType = group == ObjType::Player ? (UINT)MonsterType::END : (UINT)static_cast<Monster*>(object)->GetMonsterType();
			if (iconImages[iconType] == nullptr)
			{
				continue;
			}

			// the chunk the object stands in: only the ones held in groundDC
			const Vec2D pos = object->GetPos();
			const Vec2D tileCoordinate(pos.x / TILESIZE + 0.5f, pos.y / TILESIZE + 0.5f);
			const POINT objectChunk = { (LONG)floorf(tileCoordinate.x / tileperChunk), (LONG)floorf(tileCoordinate.y / tileperChunk) };
			if (objectChunk.x < groundRange.left || objectChunk.x >= groundRange.right
				|| objectChunk.y < groundRange.top || objectChunk.y >= groundRange.bottom)
			{
				continue;
			}

			const Vec2D iconPixel(
				worldPixel.x + objectChunk.x / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[objectChunk.x % 4]
				+ (tileCoordinate.x / tileperChunk - objectChunk.x) * (chunkPixelOffsets[objectChunk.x % 4 + 1] - chunkPixelOffsets[objectChunk.x % 4])
				- iconSizes[iconType].x * 0.5f,
				worldPixel.y + objectChunk.y / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[objectChunk.y % 4]
				+ (tileCoordinate.y / tileperChunk - objectChunk.y) * (chunkPixelOffsets[objectChunk.y % 4 + 1] - chunkPixelOffsets[objectChunk.y % 4])
				- iconSizes[iconType].y * 0.5f);

			// GDI+ drops a partly covered edge of a destination that sits between pixels, so the part under a pixel goes on the source side
			const RectF iconBounds(floorf(iconPixel.x), floorf(iconPixel.y), (REAL)(iconSizes[iconType].x + 1), (REAL)(iconSizes[iconType].y + 1));
			
			graphics.DrawImage(iconImages[iconType], iconBounds,
				iconBounds.X - iconPixel.x, iconBounds.Y - iconPixel.y, iconBounds.Width, iconBounds.Height, UnitPixel);
		}
	}
}

void Map::BakeChunk(POINT chunk)
{
	const int levelIndex = maxZoomLevel - zoomLevel;
	const int bakeLevelIndex = levelIndex - bakeLevelOffset;
	const int* chunkPixelOffsets = groundChunkPixels[bakeLevelIndex];

	const POINT slotCounts = {
		min(maxChunkCounts.x, (LONG)groundChunkIndices[levelIndex][1]),
		min(maxChunkCounts.y, (LONG)groundChunkIndices[levelIndex][0])
	};

	const POINT slot = {
		chunk.x % groundChunkIndices[levelIndex][1],
		chunk.y % groundChunkIndices[levelIndex][0]
	};

	const POINT slotPixel = {
		groundDCSize.x / 2 - (slotCounts.x / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[slotCounts.x % 4]) / 2
			+ slot.x / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[slot.x % 4],
		groundDCSize.y / 2 - (slotCounts.y / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[slotCounts.y % 4]) / 2
			+ slot.y / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[slot.y % 4]
	};

	const POINT chunkPixelInCycle = {
		chunkPixelOffsets[chunk.x % 4],
		chunkPixelOffsets[chunk.y % 4]
	};

	const vector<vector<Terrain>>& terrains = scene->GetWorld()->getTerrains();

	for (LONG y = chunk.y * tileperChunk; y < (chunk.y + 1) * tileperChunk; ++y)
	{
		for (LONG x = chunk.x * tileperChunk; x < (chunk.x + 1) * tileperChunk; ++x)
		{
			Atlas* atlas = cachedTileAtlases[bakeLevelIndex][(UINT)terrains[y][x].getTileType()];
			if (atlas == nullptr)
			{
				continue;
			}

			const RECT tileRegion = atlas->GetRegion(x, y);

			BitBlt(groundDC,
				slotPixel.x + tileRegion.left - chunkPixelInCycle.x,
				slotPixel.y + tileRegion.top - chunkPixelInCycle.y,
				tileRegion.right - tileRegion.left, tileRegion.bottom - tileRegion.top,
				atlas->GetTexture()->GetDC(), tileRegion.left, tileRegion.top, SRCCOPY);
		}
	}
}

/// <summary>
/// Adapt the frame to the size of the UI it belongs to (the window at this UI's scale), and bake it into frameDC for render.
/// The frame is not moved by drawTransformer: render stamps frameDC 1:1 with its center on this UI's origin.
/// </summary>
void Map::BakeFrame()
{
	Image* frameImage = frame.GetTexture()->GetImage();
	if (frameImage == nullptr)
	{
		return;
	}

	Vec2D windowSize = UIMgr::GetInst()->GetWindowResolution();
	int width = (int)roundf(windowSize.x * transform.scale.x);
	int height = (int)roundf(windowSize.y * transform.scale.y);

	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	info.bmiHeader.biWidth = width;
	info.bmiHeader.biHeight = -height;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;

	void* pixels = nullptr;
	HBITMAP bakedBitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
	if (bakedBitmap == nullptr)
	{
		return;
	}

	Status bakeStatus = GenericError;
	{
		Bitmap bakedFrame(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)pixels);
		Graphics graphics(&bakedFrame);
		graphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
		graphics.SetPixelOffsetMode(PixelOffsetModeHighQuality);
		bakeStatus = graphics.DrawImage(frameImage, 0, 0, width, height);
	}

	HDC bakedDC = nullptr;
	if (bakeStatus == Ok)
	{
		bakedDC = CreateCompatibleDC(nullptr);
	}
	if (bakedDC == nullptr)
	{
		DeleteObject(bakedBitmap);
		return;
	}
	SelectObject(bakedDC, bakedBitmap);

	if (frameDC != nullptr)
	{
		HBITMAP frameBitmap = (HBITMAP)GetCurrentObject(frameDC, OBJ_BITMAP);
		DeleteDC(frameDC);
		DeleteObject(frameBitmap);
	}
	frameDC = bakedDC;
}

void Map::DrawGround(HDC targetDC, RECT area)
{
	const int* chunkPixelOffsets = groundChunkPixels[maxZoomLevel - zoomLevel - bakeLevelOffset];

	const POINT groundPixelSize = {
		(groundRange.right - groundRange.left) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.right - groundRange.left) % 4],
		(groundRange.bottom - groundRange.top) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.bottom - groundRange.top) % 4]
	};

	// 1. the ground in order, as one rect around the center origin  2. pushed by drawTransformer
	const POINT drawOffset = { (LONG)roundf(drawTransformer.position.x), (LONG)roundf(drawTransformer.position.y) };
	const RECT targetGround = {
		drawOffset.x - groundPixelSize.x / 2, drawOffset.y - groundPixelSize.y / 2,
		drawOffset.x - groundPixelSize.x / 2 + groundPixelSize.x, drawOffset.y - groundPixelSize.y / 2 + groundPixelSize.y
	};

	// 3. only the part inside area
	RECT targetVisible;
	if (IntersectRect(&targetVisible, &targetGround, &area))
	{
		// where that part is baked: the ground sits around the center of groundDC, rolled by the pivot
		const POINT pivotPixelOffset = {
			groundPivot.x / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundPivot.x % 4],
			groundPivot.y / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundPivot.y % 4]
		};
		const RECT sourceGround = {
			groundDCSize.x / 2 - groundPixelSize.x / 2, groundDCSize.y / 2 - groundPixelSize.y / 2,
			groundDCSize.x / 2 - groundPixelSize.x / 2 + groundPixelSize.x, groundDCSize.y / 2 - groundPixelSize.y / 2 + groundPixelSize.y
		};
		const POINT sourceVisiblePixel = {
			sourceGround.left + (targetVisible.left - targetGround.left + pivotPixelOffset.x) % groundPixelSize.x,
			sourceGround.top + (targetVisible.top - targetGround.top + pivotPixelOffset.y) % groundPixelSize.y
		};

		// the first copy runs up to the baked end, the wrapped copy continues from the baked start
		const POINT visibleSize = { targetVisible.right - targetVisible.left, targetVisible.bottom - targetVisible.top };
		const POINT firstCopySize = {
			min(visibleSize.x, sourceGround.right - sourceVisiblePixel.x),
			min(visibleSize.y, sourceGround.bottom - sourceVisiblePixel.y)
		};
		const POINT wrappedCopySize = { visibleSize.x - firstCopySize.x, visibleSize.y - firstCopySize.y };

		BitBlt(targetDC, targetVisible.left, targetVisible.top, firstCopySize.x, firstCopySize.y,
			groundDC, sourceVisiblePixel.x, sourceVisiblePixel.y, SRCCOPY);

		if (wrappedCopySize.x > 0)
		{
			BitBlt(targetDC, targetVisible.left + firstCopySize.x, targetVisible.top, wrappedCopySize.x, firstCopySize.y,
				groundDC, sourceGround.left, sourceVisiblePixel.y, SRCCOPY);
		}

		if (wrappedCopySize.y > 0)
		{
			BitBlt(targetDC, targetVisible.left, targetVisible.top + firstCopySize.y, firstCopySize.x, wrappedCopySize.y,
				groundDC, sourceVisiblePixel.x, sourceGround.top, SRCCOPY);
		}

		if (wrappedCopySize.x > 0 && wrappedCopySize.y > 0)
		{
			BitBlt(targetDC, targetVisible.left + firstCopySize.x, targetVisible.top + firstCopySize.y, wrappedCopySize.x, wrappedCopySize.y,
				groundDC, sourceGround.left, sourceGround.top, SRCCOPY);
		}
	}
}

void Map::DrawIcons(HDC targetDC, RECT area)
{
	const int* chunkPixelOffsets = groundChunkPixels[maxZoomLevel - zoomLevel - bakeLevelOffset];

	const POINT groundPixelSize = {
		(groundRange.right - groundRange.left) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.right - groundRange.left) % 4],
		(groundRange.bottom - groundRange.top) / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[(groundRange.bottom - groundRange.top) % 4]
	};

	// the icons sit on the ground: the same rect DrawGround gives the ground, and the same part of it
	const POINT drawOffset = { (LONG)roundf(drawTransformer.position.x), (LONG)roundf(drawTransformer.position.y) };
	const RECT targetGround = {
		drawOffset.x - groundPixelSize.x / 2, drawOffset.y - groundPixelSize.y / 2,
		drawOffset.x - groundPixelSize.x / 2 + groundPixelSize.x, drawOffset.y - groundPixelSize.y / 2 + groundPixelSize.y
	};

	RECT targetVisible;
	if (IntersectRect(&targetVisible, &targetGround, &area))
	{
		// where that part is in iconDC: the area sits around the center as in groundDC, but in order, so there is no pivot
		const POINT sourceVisiblePixel = {
			groundDCSize.x / 2 - groundPixelSize.x / 2 + targetVisible.left - targetGround.left,
			groundDCSize.y / 2 - groundPixelSize.y / 2 + targetVisible.top - targetGround.top
		};

		BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
		AlphaBlend(targetDC, targetVisible.left, targetVisible.top, targetVisible.right - targetVisible.left, targetVisible.bottom - targetVisible.top,
			iconDC, sourceVisiblePixel.x, sourceVisiblePixel.y, targetVisible.right - targetVisible.left, targetVisible.bottom - targetVisible.top, blend);
	}
}

void Map::update()
{
	if (isIconDirty)
	{
		PrepareIcons();
		isIconDirty = false;
	}
}

void Map::render(HDC hdc)
{
	if (drawDC == nullptr || frameDC == nullptr)
	{
		return;
	}

	// the view this map shows: the area the window gives it by its own scale, around the center of drawDC
	const Vec2D windowSize = UIMgr::GetInst()->GetWindowResolution();
	const POINT viewSize = { (LONG)roundf(windowSize.x * transform.scale.x), (LONG)roundf(windowSize.y * transform.scale.y) };
	const RECT view = { -viewSize.x / 2, -viewSize.y / 2, viewSize.x - viewSize.x / 2, viewSize.y - viewSize.y / 2 };

	// 1. ground 2. icons 3. frame, composed on drawDC
	PatBlt(drawDC, view.left, view.top, viewSize.x, viewSize.y, BLACKNESS);
	DrawGround(drawDC, view);
	DrawIcons(drawDC, view);

	BITMAP stamp = {};
	GetObject(GetCurrentObject(frameDC, OBJ_BITMAP), sizeof(BITMAP), &stamp);
	BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
	AlphaBlend(drawDC, -stamp.bmWidth / 2, -stamp.bmHeight / 2, stamp.bmWidth, stamp.bmHeight, frameDC, 0, 0, stamp.bmWidth, stamp.bmHeight, blend);

	// then stamped on the main DC where this transform puts it
	const Transform mapFinal = transform.GetFinalTransform();
	BitBlt(hdc, (int)roundf(mapFinal.position.x) + view.left, (int)roundf(mapFinal.position.y) + view.top, viewSize.x, viewSize.y, drawDC, view.left, view.top, SRCCOPY);
}

void Map::Execute(const InputContext& ctx)
{
	const Transform mapFinal = transform.GetFinalTransform();
	const Vec2D canvasResolution = UIMgr::GetInst()->GetCanvasResolution();

	// if the mouse is outside the map, do not process zoom or drag
	if (fabsf(ctx.mouse.pos.x - mapFinal.position.x) > canvasResolution.x * mapFinal.scale.x * 0.5f
		|| fabsf(ctx.mouse.pos.y - mapFinal.position.y) > canvasResolution.y * mapFinal.scale.y * 0.5f)
	{
		return;
	}

	int previousZoomLevel = zoomLevel;
	if (ctx.mouse.wheel > 0)
	{
		zoomLevel = min(maxZoomLevel, zoomLevel + 1);
	}
	else if (ctx.mouse.wheel < 0)
	{
		zoomLevel = max(minZoomLevel - bakeLevelOffset, zoomLevel - 1);
	}

	if (zoomLevel != previousZoomLevel)
	{
		float zoomScale = powf(2.f, (zoomLevel + bakeLevelOffset) * 0.5f);
		float ratio = zoomScale / drawTransformer.scale.y;

		drawTransformer.scale = Vec2D(zoomScale, zoomScale);
		drawTransformer.position = drawTransformer.position * Vec2D(ratio, ratio);
		ResizeGroundRange();
	}

	if ((ctx.keys[(int)KEY::LBUTTON].eState == KEY_STATE::PRESS
		|| ctx.keys[(int)KEY::LBUTTON].eState == KEY_STATE::KEYUP)
		&& (ctx.mouse.delta.x != 0.f || ctx.mouse.delta.y != 0.f))
	{
		RollChunk(Vec2D(ctx.mouse.delta));
	}
}

void Map::Refresh()
{
	// Load the map textures for each tile type from the resource manager, using the naming convention "Map_<TileName>_000.png"
	for (UINT i = 0; i < (UINT)TileType::END; ++i)
	{
		wstring tileName = EnumString::ToWString((TileType)i);
		wstring originKey = L"Map_" + tileName + L"_000.png";
		Texture* origin = ResourceMgr::GetInst()->FindTexture(originKey);
		if (origin == nullptr || origin->GetImage() == nullptr)
		{
			continue;
		}

		// Create cached map textures for each zoom level, using the original texture scaled to the cell size of each level
		float originScale = 1.f / pixelperTile;
		for (int level = minZoomLevel; level <= maxZoomLevel; ++level)
		{
			int index = maxZoomLevel - level;
			if (cachedTileAtlases[index][i] != nullptr)
			{
				continue;
			}

			float tileSize = pixelperTile * powf(2.f, level * 0.5f);
			UINT width = (UINT)max(1.f, roundf(origin->GetImage()->GetWidth() * originScale * tileSize));
			UINT height = (UINT)max(1.f, roundf(origin->GetImage()->GetHeight() * originScale * tileSize));

			Atlas* atlas = new Atlas;
			atlas->SetTexture(ResourceMgr::GetInst()->CreateResource<Texture>(originKey + L"@L" + to_wstring(level), origin, width, height));
			atlas->GetTransform().scale = Vec2D(1.f / tileSize, 1.f / tileSize);
			atlas->SetGrid(tileSize);
			cachedTileAtlases[index][i] = atlas;
		}
	}

	// Load the player and monster icons for each type from the resource manager, using the naming convention "Icon_<MonsterName>_000.png"
	wstring iconPath = PathMgr::GetInst()->GetContentPath();
	iconPath += L"\\Textures\\UI\\Icon\\";
	wstring playerKey = L"Icon_Wilson_000.png";
	Texture* playerOrigin = ResourceMgr::GetInst()->LoadTexture(playerKey, iconPath + L"Wilson\\" + playerKey);
	if (playerOrigin->GetImage() != nullptr)
	{
		float originScale = 2.f / (pixelperTile * maxZoomScale);

		// Create cached player icons for each zoom level, using the original texture and scaling it down to the appropriate size for each level
		for (int level = minZoomLevel; level <= maxZoomLevel; ++level)
		{
			int index = maxZoomLevel - level;
			if (cachedIcons[index][(UINT)MonsterType::END] != nullptr)
			{
				continue;
			}

			float tileSize = pixelperTile * powf(2.f, level * 0.5f);
			UINT width = (UINT)max(1.f, roundf(playerOrigin->GetImage()->GetWidth() * originScale * tileSize));
			UINT height = (UINT)max(1.f, roundf(playerOrigin->GetImage()->GetHeight() * originScale * tileSize));

			Sprite* icon = new Sprite;
			icon->SetTexture(ResourceMgr::GetInst()->CreateResource<Texture>(playerKey + L"@L" + to_wstring(level), playerOrigin, width, height));
			icon->GetTransform().scale = Vec2D(1.f / tileSize, 1.f / tileSize);
			cachedIcons[index][(UINT)MonsterType::END] = icon;
		}
	}

	for (UINT i = 0; i < (UINT)MonsterType::END; ++i)
	{
		wstring monsterName = EnumString::ToWString((MonsterType)i);
		wstring originKey = L"Icon_" + monsterName + L"_000.png";
		Texture* origin = ResourceMgr::GetInst()->LoadTexture(originKey, iconPath + monsterName + L"\\" + originKey);
		if (origin->GetImage() == nullptr)
		{
			continue;
		}

		// Create cached monster icons for each zoom level, using the original texture and scaling it down to the appropriate size for each level
		float originScale = 2.f / (pixelperTile * maxZoomScale);
		for (int level = minZoomLevel; level <= maxZoomLevel; ++level)
		{
			int index = maxZoomLevel - level;
			if (cachedIcons[index][i] != nullptr)
			{
				continue;
			}

			float tileSize = pixelperTile * powf(2.f, level * 0.5f);
			UINT width = (UINT)max(1.f, roundf(origin->GetImage()->GetWidth() * originScale * tileSize));
			UINT height = (UINT)max(1.f, roundf(origin->GetImage()->GetHeight() * originScale * tileSize));

			Sprite* icon = new Sprite;
			icon->SetTexture(ResourceMgr::GetInst()->CreateResource<Texture>(originKey + L"@L" + to_wstring(level), origin, width, height));
			icon->GetTransform().scale = Vec2D(1.f / tileSize, 1.f / tileSize);
			cachedIcons[index][i] = icon;
		}
	}
	
	scene = SceneMgr::GetInst()->GetCurScene();

	if (scene == nullptr || scene->GetWorld() == nullptr)
	{
		return;
	}

	// reset inner memberParams
	zoomLevel = 0;
	drawTransformer.position = Vec2D(0.f, 0.f);
	const float zoomScale = powf(2.f, (zoomLevel + bakeLevelOffset) * 0.5f);
	drawTransformer.scale = Vec2D(zoomScale, zoomScale);

	// Set new World based data to Members
	Vec2D worldSize = scene->GetWorld()->getWorldSize();
	maxChunkCounts = { ((LONG)worldSize.x + tileperChunk - 1) / tileperChunk, ((LONG)worldSize.y + tileperChunk - 1) / tileperChunk };

	// default origin Position is based On Player's SpawnPosition 
	Vec2D spawnPos = scene->GetWorld()->getSpawnPos();
	POINT spawnChunk = { (LONG)floorf(spawnPos.x / TILESIZE + 0.5f) / tileperChunk, (LONG)floorf(spawnPos.y / TILESIZE + 0.5f) / tileperChunk };

	// adapt world Size based groundRange of pre baked Chunks
	groundRange = { spawnChunk.x, spawnChunk.y, spawnChunk.x + 1, spawnChunk.y + 1 };
	ResizeGroundRange();

	// rebase transformer's position to Center offset based On Origin Chunk 
	drawTransformer.position = Vec2D(
		((groundRange.left + groundRange.right) * tileperChunk * 0.5f - 0.5f - spawnPos.x / TILESIZE) * pixelperTile * drawTransformer.scale.x,
		((groundRange.top + groundRange.bottom) * tileperChunk * 0.5f - 0.5f - spawnPos.y / TILESIZE) * pixelperTile * drawTransformer.scale.y);

	// prebake cached bitmap to render 
	BakeFrame();
}

void Map::Resize()
{
	BakeFrame();
}

void Map::ResizeGroundRange()
{
	const int levelIndex = maxZoomLevel - zoomLevel;
	const int bakeLevelIndex = levelIndex - bakeLevelOffset;
	const int* chunkPixelOffsets = groundChunkPixels[bakeLevelIndex];

	const Vec2D viewCenterPixel(
		(groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]
			+ groundRange.right / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.right % 4]) * 0.5f
		- drawTransformer.position.x * drawTransformer.scale.y / drawTransformer.scale.x,
		(groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4]
			+ groundRange.bottom / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.bottom % 4]) * 0.5f
		- drawTransformer.position.y);

	const POINT viewCenterCycle = {
		(LONG)floorf(viewCenterPixel.x / chunkPixelOffsets[4]),
		(LONG)floorf(viewCenterPixel.y / chunkPixelOffsets[4])};

	const Vec2D pixelInCycle(
		viewCenterPixel.x - viewCenterCycle.x * chunkPixelOffsets[4],
		viewCenterPixel.y - viewCenterCycle.y * chunkPixelOffsets[4]);

	const POINT viewCenterChunk = {
		viewCenterCycle.x * 4 + (pixelInCycle.x >= chunkPixelOffsets[1]) + (pixelInCycle.x >= chunkPixelOffsets[2]) + (pixelInCycle.x >= chunkPixelOffsets[3]),
		viewCenterCycle.y * 4 + (pixelInCycle.y >= chunkPixelOffsets[1]) + (pixelInCycle.y >= chunkPixelOffsets[2]) + (pixelInCycle.y >= chunkPixelOffsets[3])};

	const POINT chunkCounts = {
		min((LONG)groundChunkIndices[levelIndex][1], maxChunkCounts.x),
		min((LONG)groundChunkIndices[levelIndex][0], maxChunkCounts.y)};

	groundRange.left = max(0L, min(maxChunkCounts.x - chunkCounts.x, viewCenterChunk.x - chunkCounts.x / 2));
	groundRange.top = max(0L, min(maxChunkCounts.y - chunkCounts.y, viewCenterChunk.y - chunkCounts.y / 2));
	groundRange.right = groundRange.left + chunkCounts.x;
	groundRange.bottom = groundRange.top + chunkCounts.y;

	groundPivot = {
		groundRange.left % groundChunkIndices[levelIndex][1],
		groundRange.top % groundChunkIndices[levelIndex][0]};

	drawTransformer.position = Vec2D(
		((groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]
			+ groundRange.right / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.right % 4]) * 0.5f - viewCenterPixel.x)
		* drawTransformer.scale.x / drawTransformer.scale.y,
		(groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4]
			+ groundRange.bottom / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.bottom % 4]) * 0.5f
		- viewCenterPixel.y);

	for (LONG y = groundRange.top; y < groundRange.bottom; ++y)
	{
		for (LONG x = groundRange.left; x < groundRange.right; ++x)
		{
			BakeChunk({ x, y });
		}
	}
	isIconDirty = true;
}

void Map::RollChunk(Vec2D delta)
{
	if (IsRectEmpty(&groundRange))
	{
		return;
	}

	drawTransformer.position += delta;

	const int levelIndex = maxZoomLevel - zoomLevel;
	const int bakeLevelIndex = levelIndex - bakeLevelOffset;
	const int* chunkPixelOffsets = groundChunkPixels[bakeLevelIndex];

	const Vec2D viewCenterPixel(
		(groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]
			+ groundRange.right / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.right % 4]) * 0.5f
		- drawTransformer.position.x * drawTransformer.scale.y / drawTransformer.scale.x,
		(groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4]
			+ groundRange.bottom / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.bottom % 4]) * 0.5f
		- drawTransformer.position.y);

	const POINT viewCenterCycle = {
		(LONG)floorf(viewCenterPixel.x / chunkPixelOffsets[4]),
		(LONG)floorf(viewCenterPixel.y / chunkPixelOffsets[4])
	};

	const Vec2D pixelInCycle(
		viewCenterPixel.x - viewCenterCycle.x * chunkPixelOffsets[4],
		viewCenterPixel.y - viewCenterCycle.y * chunkPixelOffsets[4]);

	const POINT viewCenterChunk = {
		viewCenterCycle.x * 4 + (pixelInCycle.x >= chunkPixelOffsets[1]) + (pixelInCycle.x >= chunkPixelOffsets[2]) + (pixelInCycle.x >= chunkPixelOffsets[3]),
		viewCenterCycle.y * 4 + (pixelInCycle.y >= chunkPixelOffsets[1]) + (pixelInCycle.y >= chunkPixelOffsets[2]) + (pixelInCycle.y >= chunkPixelOffsets[3])
	};

	POINT chunkShift = {
		viewCenterChunk.x - (groundRange.left + groundRange.right) / 2,
		viewCenterChunk.y - (groundRange.top + groundRange.bottom) / 2
	};

	chunkShift.x = max(-groundRange.left, min(maxChunkCounts.x - groundRange.right, chunkShift.x));
	chunkShift.y = max(-groundRange.top, min(maxChunkCounts.y - groundRange.bottom, chunkShift.y));

	if (chunkShift.x == 0 && chunkShift.y == 0)
	{
		return;
	}

	OffsetRect(&groundRange, chunkShift.x, chunkShift.y);

	groundPivot = {
		groundRange.left % groundChunkIndices[levelIndex][1],
		groundRange.top % groundChunkIndices[levelIndex][0]
	};

	drawTransformer.position = Vec2D(
		((groundRange.left / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.left % 4]
			+ groundRange.right / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.right % 4]) * 0.5f - viewCenterPixel.x)
		* drawTransformer.scale.x / drawTransformer.scale.y,
		(groundRange.top / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.top % 4]
			+ groundRange.bottom / 4 * chunkPixelOffsets[4] + chunkPixelOffsets[groundRange.bottom % 4]) * 0.5f
		- viewCenterPixel.y);

	for (LONG y = groundRange.top; y < groundRange.bottom; ++y)
	{
		for (LONG x = groundRange.left; x < groundRange.right; ++x)
		{
			if (x + chunkShift.x < groundRange.left || x + chunkShift.x >= groundRange.right
				|| y + chunkShift.y < groundRange.top || y + chunkShift.y >= groundRange.bottom)
			{
				BakeChunk({ x, y });
			}
		}
	}
	isIconDirty = true;
}

#pragma region Regacy 
/*
void Map::BakeGround()
{
	if (scene == nullptr || scene->GetWorld() == nullptr)
	{
		return;
	}
	const World* world = scene->GetWorld();

	Image* frameImage = frame.GetTexture()->GetImage();
	if (frameImage == nullptr)
	{
		return;
	}

	// Keep the chunks of groundChunkIndices around the visible tiles baked in groundDC with the atlases of the current zoomLevel.
	// The move of drawTransformer is not baked: a drag inside the chunks groundDC holds bakes nothing, render moves groundDC.
	// A drag past them rolls the slots instead of pushing groundDC: chunk (x, y) always sits in slot (x % chunk columns, y % chunk rows),
	// so a chunk brought in lands on the slot of the chunk that left on the other side and only those slots are baked, groundDC is never copied onto itself.
	// The cost is that groundDC's slots wrap at groundRange's first chunk, so render draws it in up to 4 pieces (see render).
	// A zoom or a world change (groundRange emptied) bakes every chunk on a new board.
	int index = maxZoomLevel - zoomLevel;
	Atlas* sheet = nullptr;	// every tile type's atlas of a zoomLevel has the same sheet size and regions; only these are read from itint index = maxZoomLevel - zoomLevel;
	for (size_t i = 0; i < cachedTileAtlases[index].size() && sheet == nullptr; ++i)
	{
		sheet = cachedTileAtlases[index][i];
	}
	if (sheet == nullptr)
	{
		return;
	}
	int sheetHeight = (int)sheet->GetTexture()->GetImage()->GetHeight();
	int sheetWidth = (int)sheet->GetTexture()->GetImage()->GetWidth();
	int sheetTiles = (int)roundf(sheetWidth / (pixelperTile * powf(2.f, zoomLevel * 0.5f)));	// tiles per sheet side, as Atlas::SetGrid counts them

	Transform mapFinal = transform.GetFinalTransform();
	int height = (int)roundf(frameImage->GetHeight() * mapFinal.scale.y);
	int width = (int)roundf(frameImage->GetWidth() * mapFinal.scale.x);

	Transform drawFinal = drawTransformer.GetFinalTransform();
	float cellHeight = pixelperTile * drawFinal.scale.y;
	float cellWidth = pixelperTile * drawFinal.scale.x;
	float originY = (float)(height / 2) + drawFinal.position.y - roundf(mapFinal.position.y);
	float originX = (float)(width / 2) + drawFinal.position.x - roundf(mapFinal.position.x);

	// the chunk window: the definition table cut to the world, from one chunk before the chunk of the first visible tile, kept inside the world
	Vec2D worldSize = world->getWorldSize();
	int worldChunkRows = ((int)worldSize.y + tileperChunk - 1) / tileperChunk;
	int worldChunkColumns = ((int)worldSize.x + tileperChunk - 1) / tileperChunk;
	int chunkRows = min(groundChunkIndices[index][0], worldChunkRows);
	int chunkColumns = min(groundChunkIndices[index][1], worldChunkColumns);
	int firstChunkY = (int)floorf(floorf(-originY / cellHeight + 0.5f) / tileperChunk);
	int firstChunkX = (int)floorf(floorf(-originX / cellWidth + 0.5f) / tileperChunk);

	RECT range = {};
	range.top = max(0, min(firstChunkY - 1, worldChunkRows - chunkRows));
	range.left = max(0, min(firstChunkX - 1, worldChunkColumns - chunkColumns));
	range.bottom = range.top + chunkRows;
	range.right = range.left + chunkColumns;
	if (EqualRect(&range, &groundRange))
	{
		return;
	}

	int boardTileRows = chunkRows * tileperChunk;
	int boardTileColumns = chunkColumns * tileperChunk;
	if (groundDC == nullptr || IsRectEmpty(&groundRange))
	{
		// a new board. Slot pixels follow the atlas grid, not tile * tile size: whole sheets for every sheetTiles tiles, then the region inside the sheet,
		// because odd zoomLevels have 11 and 12 pixel tiles and a slot must keep the pixels the atlas gives its tile
		BITMAPINFO info = {};
		info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		info.bmiHeader.biWidth = (boardTileColumns / sheetTiles) * sheetWidth + sheet->GetRegion(boardTileColumns, 0).left;
		info.bmiHeader.biHeight = -((boardTileRows / sheetTiles) * sheetHeight + sheet->GetRegion(0, boardTileRows).top);
		info.bmiHeader.biPlanes = 1;
		info.bmiHeader.biBitCount = 32;
		info.bmiHeader.biCompression = BI_RGB;

		void* pixels = nullptr;
		HBITMAP bakedBitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
		if (bakedBitmap == nullptr)
		{
			return;
		}

		HDC bakedDC = CreateCompatibleDC(nullptr);
		if (bakedDC == nullptr)
		{
			DeleteObject(bakedBitmap);
			return;
		}
		SelectObject(bakedDC, bakedBitmap);

		if (groundDC != nullptr)
		{
			HBITMAP groundBitmap = (HBITMAP)GetCurrentObject(groundDC, OBJ_BITMAP);
			DeleteDC(groundDC);
			DeleteObject(groundBitmap);
		}
		groundDC = bakedDC;
		groundRange = {};
	}

	// the chunks the board already holds; nothing held makes the whole window one band of rows
	RECT held = {};
	if (IntersectRect(&held, &range, &groundRange) == FALSE)
	{
		held = { range.left, range.top, range.left, range.top };
	}

	// bands brought in: chunk rows above and below (all columns), then chunk columns left and right (the rows already held)
	RECT bands[4] = {
		{ range.left, range.top, range.right, held.top },
		{ range.left, held.bottom, range.right, range.bottom },
		{ range.left, held.top, held.left, held.bottom },
		{ held.right, held.top, range.right, held.bottom },
	};

	const vector<vector<Terrain>>& terrains = world->getTerrains();
	for (const RECT& band : bands)
	{
		for (int y = band.top * tileperChunk; y < band.bottom * tileperChunk && y < (int)worldSize.y; ++y)
		{
			int slotY = y % boardTileRows;
			int top = (slotY / sheetTiles) * sheetHeight + sheet->GetRegion(0, slotY).top;
			for (int x = band.left * tileperChunk; x < band.right * tileperChunk && x < (int)worldSize.x; ++x)
			{
				int slotX = x % boardTileColumns;
				int left = (slotX / sheetTiles) * sheetWidth + sheet->GetRegion(slotX, 0).left;

				Atlas* atlas = cachedTileAtlases[index][(UINT)terrains[y][x].getTileType()];
				if (atlas == nullptr)
				{
					RECT slot = sheet->GetRegion(slotX, slotY);
					PatBlt(groundDC, left, top, slot.right - slot.left, slot.bottom - slot.top, BLACKNESS);
					continue;
				}

				RECT region = atlas->GetRegion(x, y);
				BitBlt(groundDC, left, top, region.right - region.left, region.bottom - region.top,
					atlas->GetTexture()->GetDC(), region.left, region.top, SRCCOPY);
			}
		}
	}
	groundRange = range;
}
*/
#pragma endregion
