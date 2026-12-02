#include "pch.h"
#include "HUD.h"
#include "Core.h"

void HUD::OnOpen()
{
	minimap.SetOpen(true);
}

HUD::HUD() : UI(L"HUD")
{
	minimap.SetParent(&transform);
}

HUD::~HUD()
{
}

void HUD::update()
{
	if (minimap.IsOpen())
	{
		minimap.update();
	}
}

void HUD::render(HDC hdc)
{
	if (minimap.IsOpen())
	{
		//minimap.render(hdc);
	}
}

void HUD::Resize()
{
	minimap.Resize();
}