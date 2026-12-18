#include "pch.h"
#include "UIMgr.h"
#include "UI.h"
#include "HUD.h"
#include "Map.h"
#include "Core.h"
#include "GameMgr.h"

UIMgr::UIMgr()
	: uis{}
	, focusedUI(nullptr)
	, canvas(Vec2D(), Vec2D(), nullptr)
	, canvasResolution(1920.f, 1080.f)
{
}

UIMgr::~UIMgr()
{
	Safe_Delete_Vec<UI*>(uis);
}

void UIMgr::init()
{
	uis.push_back(new HUD);
	uis.push_back(new Map);

	for (size_t i = 0; i < uis.size(); ++i)
	{
		uis[i]->SetParent(&canvas);
	}
}

void UIMgr::RegisterUI(UI* ui)
{
	uis.push_back(ui);
	ui->SetParent(&canvas);
}

void UIMgr::update()
{
	POINT resolution = Core::GetInst()->GetResolution();
	Vec2D scale(resolution.x / canvasResolution.x, resolution.y / canvasResolution.y);
	if (scale.x != canvas.scale.x || scale.y != canvas.scale.y)
	{
		canvas.scale = scale;

		for (size_t i = 0; i < uis.size(); ++i)
		{
			uis[i]->Resize();
		}
	}

	for (int i = (int)uis.size() - 1; i >= 0; --i)
	{
		uis[i]->update();
	}
}

void UIMgr::render(HDC hdc)
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		if (uis[i]->IsOpen())
		{
			uis[i]->render(hdc);
		}
	}
}

UI* UIMgr::FindUI(const wstring& target)
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		if (uis[i]->GetName() != target)
		{
			continue;
		}
		return uis[i];
	}
	return nullptr;
}

void UIMgr::ToggleMap()
{
	bool isOpen = !FindUI(L"Map")->IsOpen();
	if (GameMgr::GetInst()->RequestChangeGameState(isOpen ? GameState::Pause : GameState::Play) == false)
	{
		return;
	}

	CloseAll();
	OpenTargetUI(isOpen ? L"Map" : L"HUD");
}

void UIMgr::OpenTargetUI(const wstring& target)
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		if (uis[i]->GetName() == target)
		{
			uis[i]->SetOpen(true);
			focusedUI = uis[i];
			return;
		}
	}
}

void UIMgr::CloseTargetUI(const wstring& target)
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		if (uis[i]->GetName() == target)
		{
			uis[i]->SetOpen(false);
			if (focusedUI != uis[i])
			{
				return;
			}
			focusedUI = nullptr;
			return;
		}
	}
}

void UIMgr::CloseAll()
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		uis[i]->SetOpen(false);
	}
	focusedUI = nullptr;
}

void UIMgr::Execute(const InputContext& ctx)
{
	if (focusedUI != nullptr)
	{
		focusedUI->Execute(ctx);
	}
}

void UIMgr::Refresh(const wstring& target)
{
	for (size_t i = 0; i < uis.size(); ++i)
	{
		if (uis[i]->GetName() == target)
		{
			uis[i]->Refresh();
			return;
		}
	}
}
