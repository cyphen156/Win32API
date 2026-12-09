#include "pch.h"
#include "Scene_Cave.h"
#include "CameraMgr.h"
#include "UIMgr.h"

Scene_Cave::Scene_Cave()
{
}

Scene_Cave::~Scene_Cave()
{
}

void Scene_Cave::Enter()
{
	UIMgr::GetInst()->Refresh(L"Map");
	UIMgr::GetInst()->Refresh(L"HUD");
	// 씬 전환 시 카메라 위치 갱신 및 HUD UI 활성화
	CameraMgr::GetInst()->Update();
	UIMgr::GetInst()->OpenTargetUI(L"HUD");
}

void Scene_Cave::Exit()
{
	UIMgr::GetInst()->CloseTargetUI(L"HUD");
}