#include "pch.h"
#include "HUD.h"
#include "Core.h"

HUD::HUD() : UI(L"HUD")
{
	minimap.SetParent(&transform);
}

HUD::~HUD()
{
}

void HUD::OnOpen()
{
	minimap.SetOpen(true);
}

void HUD::OnClose()
{
	minimap.SetOpen(false);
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
		minimap.render(hdc);
	}
}

void HUD::Execute(const InputContext& ctx)
{
	if (minimap.IsOpen())
	{
		minimap.Execute(ctx);
	}
}

void HUD::Refresh()
{
	minimap.Refresh();
}

void HUD::Resize()
{
	minimap.Resize();
}
