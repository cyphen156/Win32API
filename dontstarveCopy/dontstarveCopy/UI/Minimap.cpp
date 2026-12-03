#include "pch.h"
#include "Minimap.h"
#include "CameraMgr.h"
#include "Texture.h"
#include "Scene.h"
#include "World.h"

Minimap::Minimap()
	: previousLookAt()
{
	name = L"Minimap";
	// Set the position and scale of the minimap to be in the top-right corner of the screen
	this->transform.scale = Vec2D(0.25f, 0.25f);
	this->transform.position = Vec2D(700.f, -385.f);
	bakeLevelOffset = (int)roundf(2.f * log2f(transform.scale.y));

	InitBoards();
}

Minimap::~Minimap()
{
}

void Minimap::OnOpen()
{
}

void Minimap::update()
{
	const int* chunkPixelOffsets = groundChunkPixels[maxZoomLevel - zoomLevel - bakeLevelOffset];
	Vec2D lookAt = CameraMgr::GetInst()->GetLookAt();
	Vec2D delta(
		(previousLookAt.x - lookAt.x) / TILESIZE * chunkPixelOffsets[4] / (4 * tileperChunk),
		(previousLookAt.y - lookAt.y) / TILESIZE * chunkPixelOffsets[4] / (4 * tileperChunk));
	previousLookAt = lookAt;

	RollChunk(delta);

	PrepareIcons();
}

void Minimap::Refresh()
{
	Map::Refresh();

	if (scene == nullptr || scene->GetWorld() == nullptr)
	{
		return;
	}

	previousLookAt = scene->GetWorld()->getSpawnPos();
}