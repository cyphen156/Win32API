#include "pch.h"
#include "Scene_Start.h"
#include "UIMgr.h"
#include "PathMgr.h"
#include "Menu.h"
#include "Loading.h"
#include "GeneratingWorld.h"

Scene_Start::Scene_Start()
{
}

Scene_Start::~Scene_Start()
{
}

void Scene_Start::update()
{
	Scene::update();
}

void Scene_Start::render(HDC hdc)
{
	Scene::render(hdc);
}

void Scene_Start::Enter()
{
	UIMgr::GetInst()->OpenTargetUI(L"Menu");
}

void Scene_Start::Exit()
{
	UIMgr::GetInst()->CloseTargetUI(L"Menu");
}

void Scene_Start::OnCreate()
{
	UIMgr::GetInst()->RegisterUI(new Menu);
	UIMgr::GetInst()->RegisterUI(new Loading);
	UIMgr::GetInst()->RegisterUI(new GeneratingWorld);
}

void Scene_Start::OnDestroy()
{
}
