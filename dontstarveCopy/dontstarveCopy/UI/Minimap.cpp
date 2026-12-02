#include "pch.h"
#include "Minimap.h"
#include "CameraMgr.h"
#include "Texture.h"

Minimap::Minimap()
{
	name = L"Minimap";
	// Set the position and scale of the minimap to be in the top-right corner of the screen
	this->transform.scale = Vec2D(0.25f, 0.25f);
	this->transform.position = Vec2D(700.f, -385.f);
}

Minimap::~Minimap()
{
}

void Minimap::update()
{
}
