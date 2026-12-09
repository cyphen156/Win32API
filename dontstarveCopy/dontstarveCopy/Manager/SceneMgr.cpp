#include "pch.h"
#include "SceneMgr.h"
#include "Scene_Start.h"
#include "Scene_Forest.h"
#include "Scene_Cave.h"
#include "World.h"
#include "EnumString.h"
#include "WorldGenerator.h"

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
	CreateScene(SceneType::START, nullptr);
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
	switch (next)
	{
	case SceneType::START:
		break;
	case SceneType::FOREST:
	case SceneType::CAVE:
	{
		if (m_arrScene[(UINT)next] != nullptr)
		{
			break;
		}

		// 첫 시도는 지금 씬의 월드와 같은 시드 (지금 씬에 월드가 없으면 무작위)
		LARGE_INTEGER randomSeed = {};
		QueryPerformanceCounter(&randomSeed);
		const World* currentWorld = m_pCurScene == nullptr ? nullptr : m_pCurScene->GetWorld();
		unsigned int seed = currentWorld == nullptr ? (unsigned int)randomSeed.QuadPart : currentWorld->getSeed();

		// 안 되면 무작위 시드로 될 때까지
		World* world = nullptr;
		while (TryGenerateWorld(next, seed, world) == false)
		{
			QueryPerformanceCounter(&randomSeed);
			seed = (unsigned int)randomSeed.QuadPart;
		}
		CreateScene(next, world);
		break;
	}
	case SceneType::END:
		return;
	default:
		MessageBox(nullptr, L"존재하지 않는 씬으로 전환 시도!, 기존 씬으로 돌아갑니다.", L"Error", MB_OK);
		return;
	}

	if (m_pCurScene != nullptr)
	{
		m_pCurScene->Exit();
	}
	m_pCurScene = m_arrScene[(UINT)next];
	m_pCurScene->Enter();
}

bool SceneMgr::TryGenerateWorld(SceneType target, unsigned int seed, World*& world)
{
	WorldType worldType = WorldType::END;
	switch (target)
	{
	case SceneType::FOREST:
		worldType = WorldType::Forest;
		break;
	case SceneType::CAVE:
		worldType = WorldType::Cave;
		break;
	default:
		return false;
	}
	return WorldGenerator::tryGenerateWorld(worldType, seed, world);
}

bool SceneMgr::CreateScene(SceneType type, World* world)
{
	Scene* scene = nullptr;
	switch (type)
	{
	case SceneType::START:
		scene = new Scene_Start;
		break;

	case SceneType::FOREST:
		scene = new Scene_Forest;
		break;

	case SceneType::CAVE:
		scene = new Scene_Cave;
		break;

	case SceneType::END:
		break;
	default:
		break;
	}

	// 씬 생성 실패 시 false 반환
	if (scene == nullptr)
	{
		delete world;
		return false;
	}

	scene->SetName(EnumString::ToWString(type));
	scene->SetWorld(world);
	scene->OnCreate();

	m_arrScene[(UINT)type] = scene;
	return true;
}
