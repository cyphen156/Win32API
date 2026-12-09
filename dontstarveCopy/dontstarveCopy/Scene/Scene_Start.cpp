#include "pch.h"
#include "Scene_Start.h"
#include "UIMgr.h"
#include "Menu.h"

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
}

void Scene_Start::OnDestroy()
{
}
