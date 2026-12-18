#include "pch.h"
#include "Menu.h"
#include "UIMgr.h"
#include "InputMgr.h"
#include "ResourceMgr.h"
#include "PathMgr.h"
#include "Texture.h"
#include "EventMgr.h"
#include "EnumString.h"
#include "SelectGDI.h"
#include "WorldGenerator.h"
#include "Loading.h"
#include "GeneratingWorld.h"

static const float fontHeight = 28.f;
static const int backgroundCount = 4;
static const BYTE backPanelAlpha = 150;

void Menu::OnOpen()
{
}

void Menu::OnClose()
{
}

Menu::Menu()
	: UI(L"Menu")
	, seedTextField(L"Seed", L"Seed")
	, seedRandomizeButton(L"SeedRandomize", L"Random", bind(&Menu::OnSeedRandomizeClicked, this))
	, enterButton(L"Enter", L"Enter", bind(&Menu::OnEnterClicked, this))
	, selectedElement(nullptr)
	, background()
	, selectedSceneType(SceneType::FOREST)
	, font(nullptr)
	, backPanel()
	, createSceneCallback(bind(&Menu::OnCreateSceneComplete, this, placeholders::_1, placeholders::_2))
{
	LARGE_INTEGER randomCount = {};
	QueryPerformanceCounter(&randomCount);
	wchar_t indexName[8] = {};
	swprintf_s(indexName, L"%03d", (int)(randomCount.QuadPart % backgroundCount));
	wstring backgroundName = L"Menu_Background_";
	backgroundName += indexName;
	backgroundName += L".png";
	wstring backgroundPath = PathMgr::GetInst()->GetContentPath();
	backgroundPath += L"\\Textures\\Screen\\Menu\\Background\\" + backgroundName;
	background.SetTexture(ResourceMgr::GetInst()->LoadTexture(backgroundName, backgroundPath));

	wstring backPanelPath = PathMgr::GetInst()->GetContentPath();
	backPanelPath += L"\\Textures\\Screen\\Menu\\Menu_BackPanel.png";
	backPanel.SetTexture(ResourceMgr::GetInst()->LoadTexture(L"Menu_BackPanel.png", backPanelPath));

	RadioButton* forestButton = new RadioButton(EnumString::ToWString(SceneType::FOREST), L"Forest", bind(&Menu::OnWorldTypeClicked, this, SceneType::FOREST));
	RadioButton* caveButton = new RadioButton(EnumString::ToWString(SceneType::CAVE), L"Cave", bind(&Menu::OnWorldTypeClicked, this, SceneType::CAVE));
	forestButton->SetChecked(selectedSceneType == SceneType::FOREST);
	caveButton->SetChecked(selectedSceneType == SceneType::CAVE);
	worldTypeButtons.push_back(forestButton);
	worldTypeButtons.push_back(caveButton);

	Vec2D canvasResolution = UIMgr::GetInst()->GetCanvasResolution();
	background.GetTransform() = Transform(Vec2D(0.f, 0.f), Vec2D(1.f, 1.f), &transform);
	backPanel.GetTransform() = Transform(Vec2D(0.f, 233.f), Vec2D(640.f, 352.f), &transform);
	forestButton->GetTransform() = Transform(Vec2D(-150.f, 125.f), Vec2D(260.f / canvasResolution.x, 56.f / canvasResolution.y), &transform);
	caveButton->GetTransform() = Transform(Vec2D(150.f, 125.f), Vec2D(260.f / canvasResolution.x, 56.f / canvasResolution.y), &transform);
	seedTextField.GetTransform() = Transform(Vec2D(-90.f, 225.f), Vec2D(380.f / canvasResolution.x, 64.f / canvasResolution.y), &transform);
	seedRandomizeButton.GetTransform() = Transform(Vec2D(200.f, 225.f), Vec2D(160.f / canvasResolution.x, 64.f / canvasResolution.y), &transform);
	enterButton.GetTransform() = Transform(Vec2D(0.f, 333.f), Vec2D(560.f / canvasResolution.x, 72.f / canvasResolution.y), &transform);

	widgets.push_back(forestButton);
	widgets.push_back(caveButton);
	widgets.push_back(&seedTextField);
	widgets.push_back(&seedRandomizeButton);
	widgets.push_back(&enterButton);
}

Menu::~Menu()
{
	Safe_Delete_Vec(worldTypeButtons);
	if (font == nullptr)
	{
		return;
	}
	DeleteObject(font);
}

void Menu::update()
{
	if (IsOpen() == false)
	{
		return;
	}
	for (Widget* widget : widgets)
	{
		widget->update();
	}
}

void Menu::render(HDC hdc)
{
	Texture* backgroundTexture = background.GetTexture();
	HDC backgroundDC = backgroundTexture->GetDC();
	Transform backgroundFinal = background.GetTransform().GetFinalTransform();
	int backgroundWidth = (int)roundf(backgroundTexture->Width() * backgroundFinal.scale.x);
	int backgroundHeight = (int)roundf(backgroundTexture->Height() * backgroundFinal.scale.y);
	int previousStretchMode = SetStretchBltMode(hdc, COLORONCOLOR);
	StretchBlt(hdc, (int)roundf(backgroundFinal.position.x) - backgroundWidth / 2, (int)roundf(backgroundFinal.position.y) - backgroundHeight / 2, backgroundWidth, backgroundHeight,
		backgroundDC, 0, 0, backgroundTexture->Width(), backgroundTexture->Height(), SRCCOPY);
	SetStretchBltMode(hdc, previousStretchMode);

	Texture* backPanelTexture = backPanel.GetTexture();
	HDC backPanelDC = backPanelTexture->GetDC();
	Transform backPanelFinal = backPanel.GetTransform().GetFinalTransform();
	int backPanelWidth = (int)roundf(backPanelTexture->Width() * backPanelFinal.scale.x);
	int backPanelHeight = (int)roundf(backPanelTexture->Height() * backPanelFinal.scale.y);
	BLENDFUNCTION blend = { AC_SRC_OVER, 0, backPanelAlpha, 0 };
	AlphaBlend(hdc, (int)roundf(backPanelFinal.position.x) - backPanelWidth / 2, (int)roundf(backPanelFinal.position.y) - backPanelHeight / 2, backPanelWidth, backPanelHeight,
		backPanelDC, 0, 0, backPanelTexture->Width(), backPanelTexture->Height(), blend);

	SelectGDI pen(hdc, PEN_TYPE::WHITE);
	SelectGDI brush(hdc, BRUSH_TYPE::HOLLOW);
	HFONT previousFont = (HFONT)SelectObject(hdc, font);
	int previousBkMode = SetBkMode(hdc, TRANSPARENT);
	COLORREF previousTextColor = SetTextColor(hdc, RGB(255, 255, 255));

	for (Widget* widget : widgets)
	{
		widget->render(hdc);
	}

	if (selectedElement != nullptr)
	{
		RECT selectedArea = selectedElement->GetArea();
		Rectangle(hdc, selectedArea.left + 3, selectedArea.top + 3, selectedArea.right - 3, selectedArea.bottom - 3);
	}

	SetTextColor(hdc, previousTextColor);
	SetBkMode(hdc, previousBkMode);
	SelectObject(hdc, previousFont);
}

void Menu::Execute(const InputContext& ctx)
{
	if (ctx.keys[(int)KEY::LBUTTON].eState != KEY_STATE::KEYDOWN)
	{
		return;
	}
	POINT mousePosition = { (LONG)roundf(ctx.mouse.pos.x), (LONG)roundf(ctx.mouse.pos.y) };
	Widget* clickedWidget = nullptr;
	for (Widget* widget : widgets)
	{
		RECT area = widget->GetArea();
		if (PtInRect(&area, mousePosition) == FALSE)
		{
			continue;
		}
		clickedWidget = widget;
		break;
	}
	selectedElement = clickedWidget;
	if (clickedWidget == nullptr)
	{
		return;
	}
	clickedWidget->Execute(ctx);
}

void Menu::Resize()
{
	if (font != nullptr)
	{
		DeleteObject(font);
	}
	Transform menuFinal = transform.GetFinalTransform();
	font = CreateFontW(-(int)roundf(fontHeight * menuFinal.scale.y), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

void Menu::OnWorldTypeClicked(SceneType sceneType)
{
	selectedSceneType = sceneType;
	for (RadioButton* worldTypeButton : worldTypeButtons)
	{
		worldTypeButton->SetChecked(worldTypeButton->GetName() == EnumString::ToWString(sceneType));
	}
}

void Menu::OnSeedRandomizeClicked()
{
	seedTextField.SetText(to_wstring(WorldGenerator::DrawSeed()));
}

void Menu::OnEnterClicked()
{
	if (seedTextField.GetText().empty())
	{
		OnSeedRandomizeClicked();
	}

	const wstring& seedText = seedTextField.GetText();
	unsigned long long seedValue = 0;
	size_t digitCount = 0;
	for (wchar_t character : seedText)
	{
		if (character < L'0' || character > L'9')
		{
			break;
		}
		seedValue = seedValue * 10 + (character - L'0');
		++digitCount;
	}
	if (digitCount == 0 || digitCount != seedText.size() || digitCount > 10 || seedValue > UINT_MAX)
	{
		MessageBox(nullptr, L"시드는 0 ~ 4294967295 사이의 숫자여야 합니다.", L"Error", MB_OK | MB_ICONWARNING);
		return;
	}

	WorldGenerator::SetSeed((unsigned int)seedValue);
	GeneratingWorld* generatingWorld = dynamic_cast<GeneratingWorld*>(UIMgr::GetInst()->FindUI(L"GeneratingWorld"));

	if (generatingWorld != nullptr)
	{
		generatingWorld->SetBackgroundImage(selectedSceneType);
	}

	UIMgr::GetInst()->OpenTargetUI(L"GeneratingWorld");
	CreateScene(selectedSceneType, &createSceneCallback);
}

void Menu::OnCreateSceneComplete(tEvent request, bool isSucceeded)
{
	SceneType target = (SceneType)request.lParam;

	if (isSucceeded == false)
	{
		UIMgr::GetInst()->CloseTargetUI(L"GeneratingWorld");
		UIMgr::GetInst()->OpenTargetUI(L"Menu");
		MessageBox(nullptr, (EnumString::ToWString(target) + L" 생성 실패! 다른 시드로 다시 시도해 주세요.").c_str(), L"Error", MB_OK | MB_ICONWARNING);
		return;
	}

	Loading* loading = dynamic_cast<Loading*>(UIMgr::GetInst()->FindUI(L"Loading"));
	if (loading != nullptr)
	{
		loading->SetLoadingImage(target);
	}
	ChangeScene(target);
}
