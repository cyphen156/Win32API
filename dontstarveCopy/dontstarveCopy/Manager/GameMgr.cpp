#include "pch.h"
#include "GameMgr.h"
#include "SceneMgr.h"
#include "CameraMgr.h"
#include "CollisionMgr.h"
#include "UIMgr.h"
#include "Core.h"

GameMgr::GameMgr()
	: gameState(GameState::END)
{
}

GameMgr::~GameMgr()
{
}

void GameMgr::init()
{
	if (RequestChangeGameState(GameState::Init) == false)
	{
		MessageBox(nullptr, L"게임 초기화 상태 진입 실패!", L"Error", MB_OK);
		return;
	}

	SceneMgr::GetInst()->init();
}

void GameMgr::update()
{
	if (gameState == GameState::Pause)
	{
		return;
	}
	// 씬 업데이트
	SceneMgr::GetInst()->update();
	// 충돌체 업데이트
	CollisionMgr::GetInst()->update();

	CameraMgr::GetInst()->Update();
}

void GameMgr::render(HDC hdc)
{
	if (gameState == GameState::Pause)
	{
		return;
	}
	// 씬 렌더링
	SceneMgr::GetInst()->render(hdc);
}

bool GameMgr::RequestChangeGameState(GameState next)
{
	// 같은 상태로의 전이를 불허함
	if (gameState == next)
	{
		return false;
	}

	switch (next)
	{
	case GameState::Init:
		// 초기화 시작(END)
		if (gameState != GameState::END)
		{
			return false;
		}
		break;
	case GameState::Loading:
		// 시작 화면·메뉴에서 씬 연결(Ready), 게임 안 씬 연결(Play)
		if (gameState != GameState::Ready && gameState != GameState::Play)
		{
			return false;
		}
		break;
	case GameState::Ready:
		// 초기화 끝(Init), 시작 화면 연결 끝(Loading)
		if (gameState != GameState::Init && gameState != GameState::Loading)
		{
			return false;
		}
		break;
	case GameState::Play:
		// 씬 연결 끝(Loading), 지도 닫기(Pause)
		if (gameState != GameState::Loading && gameState != GameState::Pause)
		{
			return false;
		}
		break;
	case GameState::Pause:
		// 지도 열기(Play)
		if (gameState != GameState::Play)
		{
			return false;
		}
		break;
	default:
		return false;
	}
	ChangeGameState(next);
	return true;
}

void GameMgr::ChangeGameState(GameState next)
{
	switch (next)
	{
	case GameState::Init:
		break;
	case GameState::Loading:
	{
		UIMgr::GetInst()->CloseAll();
		UIMgr::GetInst()->OpenTargetUI(L"Loading");
		Core::GetInst()->renderOneFrame();
#ifdef _DEBUG
		Sleep(3000);
#endif
		break;
	}
	case GameState::Ready:
		UIMgr::GetInst()->CloseTargetUI(L"Loading");
		break;
	case GameState::Play:
		UIMgr::GetInst()->CloseTargetUI(L"Loading");
		break;
	case GameState::Pause:
		break;
	case GameState::END:
		break;
	default:
		break;
	}

	gameState = next;
}
