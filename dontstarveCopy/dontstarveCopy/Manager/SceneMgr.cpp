#include "pch.h"
#include "SceneMgr.h"
#include "Scene_Start.h"
#include "Scene_Forest.h"
#include "Scene_Cave.h"
#include "World.h"
#include "EnumString.h"
#include "WorldGenerator.h"
#include "GameMgr.h"
#include "UIMgr.h"
#include "Loading.h"

SceneMgr::SceneMgr() : m_arrScene{}, m_pCurScene{} {};

SceneMgr::~SceneMgr() 
{
	for (UINT i = 0; i < (UINT)SceneType::END; ++i)
	{
		if (m_arrScene[i] != nullptr)
		{
			delete m_arrScene[i];
		}
	}
};

void SceneMgr::init()
{
	if (CreateScene(SceneType::START) == false)
	{
		MessageBox(nullptr, L"시작 씬 생성 실패!", L"Error", MB_OK);
		return;
	}
}

void SceneMgr::update()
{
	if (m_pCurScene == nullptr)
	{
		return;
	}
	m_pCurScene->update();

	m_pCurScene->finalupdate();
}

void SceneMgr::render(HDC hdc)
{
	if (m_pCurScene == nullptr)
	{
		return;
	}
	m_pCurScene->render(hdc);
}

SceneType SceneMgr::GetCurSceneType()
{
	if (m_pCurScene == nullptr)
	{
		return SceneType::END;
	}

	for (UINT i = 0; i < (UINT)SceneType::END; ++i)
	{
		if (m_arrScene[i] != m_pCurScene)
		{
			continue;
		}
		return (SceneType)i;
	}
	return SceneType::END;
}

void SceneMgr::ChangeScene(SceneType next)
{
	GameState nextGameState = GameState::END;
	switch (next)
	{
	case SceneType::START:
		nextGameState = GameState::Ready;
		break;
	case SceneType::FOREST:
	case SceneType::CAVE:
		nextGameState = GameState::Play;
		break;
	case SceneType::END:
		return;
	default:
		MessageBox(nullptr, L"존재하지 않는 씬으로 전환 시도!, 기존 씬으로 돌아갑니다.", L"Error", MB_OK);
		return;
	}

	if (m_arrScene[(UINT)next] == nullptr)
	{
		MessageBox(nullptr, L"만들어지지 않은 씬으로 전환 시도!", L"Error", MB_OK);
		return;
	}

	if (GameMgr::GetInst()->RequestChangeGameState(GameState::Loading) == false)
	{
		MessageBox(nullptr, L"씬 전환을 시작할 수 없는 상태입니다!", L"Error", MB_OK);
		return;
	}

	if (m_pCurScene != nullptr)
	{
		m_pCurScene->Exit();
	}
	m_pCurScene = m_arrScene[(UINT)next];
	m_pCurScene->Enter();

	GameMgr::GetInst()->RequestChangeGameState(nextGameState);
}

bool SceneMgr::CreateScene(SceneType type)
{
	Scene* scene = nullptr;
	World* world = nullptr;
	switch (type)
	{
	case SceneType::START:
		scene = new Scene_Start;
		break;

	case SceneType::FOREST:
		if (WorldGenerator::tryGenerateWorld(WorldType::Forest, world) == false)
		{
			break;
		}
		scene = new Scene_Forest;
		break;

	case SceneType::CAVE:
		if (WorldGenerator::tryGenerateWorld(WorldType::Cave, world) == false)
		{
			break;
		}
		scene = new Scene_Cave;
		break;

	case SceneType::END:
		break;
	default:
		break;
	}

	if (scene == nullptr)
	{
		return false;
	}

	scene->SetName(EnumString::ToWString(type));
	scene->SetWorld(world);
	scene->OnCreate();

	Loading* loading = dynamic_cast<Loading*>(UIMgr::GetInst()->FindUI(L"Loading"));
	if (loading != nullptr && world != nullptr)
	{
		loading->FillImage(type, world->getSeed());
	}

	m_arrScene[(UINT)type] = scene;
	return true;
}
