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

	GameState previousGameState = GameMgr::GetInst()->GetGameState();
	if (GameMgr::GetInst()->RequestChangeGameState(GameState::Loading) == false)
	{
		MessageBox(nullptr, L"씬 전환을 시작할 수 없는 상태입니다!", L"Error", MB_OK);
		return;
	}

	// 불러오기는 지금 씬을 나가기 전에: 실패하면 지금 씬에 그대로 남고 전환 전 상태로 돌아감
	const World* nextWorld = m_arrScene[(UINT)next]->GetWorld();
	if (nextWorld != nullptr && WorldGenerator::LoadWorldAssets(*nextWorld) == false)
	{
		MessageBox(nullptr, L"씬 불러오기 실패! 리소스를 확인해 주세요.", L"Error", MB_OK);
		// 로딩에 들어가며 닫힌 지금 씬의 UI를 다시 열어주기 위한 임시 코드
		// 추가 확장 또는 비동기나 태스크 단위가 필요하기 때문에 임시 코드로 둠
		switch (GetCurSceneType())
		{
		case SceneType::START:
			UIMgr::GetInst()->OpenTargetUI(L"Menu");
			break;
		case SceneType::FOREST:
		case SceneType::CAVE:
			UIMgr::GetInst()->OpenTargetUI(L"HUD");
			break;
		default:
			break;
		}
		GameMgr::GetInst()->RequestChangeGameState(previousGameState);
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
	if ((UINT)type >= (UINT)SceneType::END)
	{
		return false;
	}
	if (m_arrScene[(UINT)type] != nullptr)
	{
		MessageBox(nullptr, L"이미 씬이 존재합니다!", L"Error", MB_OK);
		return false;
	}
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
