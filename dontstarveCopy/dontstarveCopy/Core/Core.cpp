#include "pch.h"
#include "Core.h"
#include "TimeMgr.h"
#include "PathMgr.h"
#include "InputMgr.h"
#include "GameMgr.h"
#include "EventMgr.h"
#include "CameraMgr.h"
#include "UIMgr.h"

Core::Core()
	: m_hWnd(0)
	, m_ptWinInfo(nullptr)
	, m_hdc(0)
	, m_hBit(0)
	, m_MemDC(0)
	, m_arrBrush{}
	, m_arrPen{}
{};

Core::~Core() 
{
	GdiplusShutdown(gdiplusToken);
	ReleaseDC(m_hWnd, m_hdc);

	DeleteDC(m_MemDC);
	DeleteObject(m_hBit);

	for (int i = 0; i < (UINT)PEN_TYPE::END; ++i)
	{
		DeleteObject(m_arrPen[i]);
	}
};

int Core::init(HWND hWnd, RECT* windowInfo)
{
	m_hWnd = hWnd;
	m_ptWinInfo = windowInfo;

	GdiplusStartupInput gdiplusStartupInput;
	if (::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL) != Ok) 
	{
		MessageBox(nullptr, L"GDI+ Initialization failed!", L"Error", MB_OK);
		return E_FAIL; // 초기화 실패
	}

	m_hdc = GetDC(m_hWnd);
	
	/*Graphics graphics(m_hdc);

	Image* image = Image::FromFile(L"D:\\project\\Win32API\\dontstarveCopy\\Output\\bin\\content\\Textures\\Player\\Idle\\Down\\Player_IDLE_DOWN_000.png");
	if (image->GetLastStatus() != Ok)
	{
		MessageBox(nullptr, L"Failed to load image.", L"Error", MB_OK);
	}

	graphics.DrawImage(image, 100, 100);*/


	// 기본 GDI 인스턴스 생성
	CreateBrushPen();
	// 매니저 초기화
	TimeMgr::GetInst()->init();
	PathMgr::GetInst()->init();
	InputMgr::GetInst()->init();
	CameraMgr::GetInst()->init();
	UIMgr::GetInst()->init();
	GameMgr::GetInst()->init();

	// 비트맵 설정
	m_hBit = CreateCompatibleBitmap(m_hdc, (int)(m_ptWinInfo->right - m_ptWinInfo->left), (int)(m_ptWinInfo->bottom - m_ptWinInfo->top));
	m_MemDC = CreateCompatibleDC(m_hdc);

	ChangeScene(SceneType::START);

	return S_OK;
}
void Core::progress()
{
	update();

	render();
	
	// event 처리
	EventMgr::GetInst()->update();
}

POINT Core::GetResolution()
{
    POINT resolution;
    resolution.x = m_ptWinInfo->right;
    resolution.y = m_ptWinInfo->bottom;
    return resolution;
}
;

void Core::CreateBrushPen()
{
	// brush
	m_arrBrush[(UINT)BRUSH_TYPE::HOLLOW] = (HBRUSH)GetStockObject(HOLLOW_BRUSH);
	m_arrBrush[(UINT)BRUSH_TYPE::WHITE] = (HBRUSH)GetStockObject(WHITE_BRUSH);

	// pen
	m_arrPen[(UINT)PEN_TYPE::RED] = (HPEN)CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
	m_arrPen[(UINT)PEN_TYPE::GREEN] = (HPEN)CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
	m_arrPen[(UINT)PEN_TYPE::BLUE] = (HPEN)CreatePen(PS_SOLID, 1, RGB(0, 0, 255));
	m_arrPen[(UINT)PEN_TYPE::BLACK] = (HPEN)CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	m_arrPen[(UINT)PEN_TYPE::WHITE] = (HPEN)CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
}

void Core::update()
{
	// 초당 프레임 동기화
	TimeMgr::GetInst()->update();

	InputMgr::GetInst()->update();
	GameMgr::GetInst()->update();
	UIMgr::GetInst()->update();
}

void Core::render()
{
	// 백 버퍼에 비트맵을 선택하고 지우기
	HBITMAP hOldBit = (HBITMAP)SelectObject(m_MemDC, m_hBit);
	PatBlt(m_MemDC, 0, 0, (int)m_ptWinInfo->right, (int)m_ptWinInfo->bottom, BLACKNESS);

	SetViewportOrgEx(m_MemDC, (int)(m_ptWinInfo->right / 2), (int)(m_ptWinInfo->bottom / 2), nullptr);

	TimeMgr::GetInst()->render();

	GameMgr::GetInst()->render(m_MemDC);

	UIMgr::GetInst()->render(m_MemDC);

	SetViewportOrgEx(m_MemDC, 0, 0, nullptr);
#ifdef _DEBUG
	SetBkMode(m_MemDC, TRANSPARENT);
	const wstring& frameText = TimeMgr::GetInst()->GetFrameText();
	SetTextColor(m_MemDC, RGB(0, 0, 0));
	TextOutW(m_MemDC, 5, 5, frameText.c_str(), (int)frameText.size());
	SetTextColor(m_MemDC, RGB(255, 255, 0));
	TextOutW(m_MemDC, 4, 4, frameText.c_str(), (int)frameText.size());
#endif

	// 백 버퍼에서 메인 DC로 그리기
	BitBlt(m_hdc, 0, 0, (int)m_ptWinInfo->right, (int)m_ptWinInfo->bottom, m_MemDC, 0, 0, SRCCOPY);
	SelectObject(m_MemDC, hOldBit);
}

