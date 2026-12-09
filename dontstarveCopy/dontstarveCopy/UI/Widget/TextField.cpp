#include "pch.h"
#include "TextField.h"
#include "Core.h"
#include "InputMgr.h"
#include "EventMgr.h"
#include "SelectGDI.h"
#include <windowsx.h>

TextField::TextField(const wstring& name, const wstring& placeholder)
	: Widget(name)
	, text()
	, placeholder(placeholder)
	, cursorPosition(0)
	, isFocus(false)
{
}

TextField::~TextField()
{
}

// 틱: 포커스인 동안 이번 프레임 사건을 들어온 순서대로 하나씩 처리한다 (InputMgr 우회, 헤더 경고 참고)
void TextField::update()
{
	if (isFocus == false)
	{
		return;
	}

	const POINT resolution = Core::GetInst()->GetResolution();
	const vector<tEvent>& events = EventMgr::GetInst()->GetEvents();
	Vec2D mousePos;		// 이번 프레임에서 마지막으로 본 마우스 자리 (가운데 원점, InputMgr와 같은 식)
	for (size_t i = 0; i < events.size(); ++i)
	{
		if (events[i].eEvent == EVENT_TYPE::MOUSE_MOVE)
		{
			mousePos = Vec2D(GET_X_LPARAM(events[i].lParam) - (int)(resolution.x / 2), GET_Y_LPARAM(events[i].lParam) - (int)(resolution.y / 2));
			continue;
		}
		if (events[i].eEvent != EVENT_TYPE::KEY_INPUT || (KEY_STATE)events[i].wParam != KEY_STATE::KEYDOWN)
		{
			continue;
		}

		int virtualKey = (int)events[i].lParam;
		switch (virtualKey)
		{
		case VK_LBUTTON:
		case VK_RBUTTON:
		{
			// 클릭 사건 바로 앞의 MOUSE_MOVE가 클릭 자리다
			RECT area = GetArea();
			POINT clickPosition = { (LONG)roundf(mousePos.x), (LONG)roundf(mousePos.y) };
			if (PtInRect(&area, clickPosition) == FALSE)
			{
				Escape();		// 자기 칸 밖 클릭
				return;
			}
			break;		// 자기 칸 안 클릭: 포커스 유지
		}
		case VK_RETURN:
			Escape();
			return;
		case VK_LEFT:
			if (cursorPosition == 0)
			{
				break;
			}
			--cursorPosition;
			break;
		case VK_RIGHT:
			if (cursorPosition >= text.size())
			{
				break;
			}
			++cursorPosition;
			break;
		case VK_BACK:
			if (cursorPosition == 0)
			{
				break;
			}
			text.erase(cursorPosition - 1, 1);
			--cursorPosition;
			break;
		default:
		{
			// 글자 키: A~Z는 소문자로, 윗줄·숫자 패드 0~9, SPACE
			wchar_t character = L'\0';
			if (virtualKey >= 'A' && virtualKey <= 'Z')
			{
				character = (wchar_t)(L'a' + (virtualKey - 'A'));
			}
			if (virtualKey >= '0' && virtualKey <= '9')
			{
				character = (wchar_t)(L'0' + (virtualKey - '0'));
			}
			if (virtualKey >= VK_NUMPAD0 && virtualKey <= VK_NUMPAD9)
			{
				character = (wchar_t)(L'0' + (virtualKey - VK_NUMPAD0));
			}
			if (virtualKey == VK_SPACE)
			{
				character = L' ';
			}
			if (character == L'\0')
			{
				break;		// 글자가 아닌 키 (SHIFT·TAB·ESC 등)
			}
			text.insert(cursorPosition, 1, character);
			++cursorPosition;
			break;
		}
		}
	}
}

void TextField::render(HDC hdc)
{
	RECT area = GetArea();
	SelectGDI brush(hdc, BRUSH_TYPE::WHITE);
	Rectangle(hdc, area.left, area.top, area.right, area.bottom);

	LONG padding = (area.bottom - area.top) / 4;
	RECT textArea = { area.left + padding, area.top, area.right - padding, area.bottom };
	const wchar_t* shownText = text.empty() ? placeholder.c_str() : text.c_str();
	COLORREF shownColor = text.empty() ? RGB(128, 128, 128) : RGB(0, 0, 0);
	COLORREF previousTextColor = SetTextColor(hdc, shownColor);
	DrawTextW(hdc, shownText, -1, &textArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	SetTextColor(hdc, previousTextColor);

	if (isFocus == false)
	{
		return;
	}
	SelectGDI pen(hdc, PEN_TYPE::BLACK);
	SIZE beforeCursor = {};
	GetTextExtentPoint32W(hdc, text.c_str(), (int)cursorPosition, &beforeCursor);
	LONG cursorX = textArea.left + beforeCursor.cx;
	MoveToEx(hdc, cursorX, area.top + padding, nullptr);
	LineTo(hdc, cursorX, area.bottom - padding);
}

void TextField::Execute(const InputContext& ctx)
{
	isFocus = true;
}

void TextField::SetText(const wstring& text)
{
	this->text = text;
	cursorPosition = this->text.size();
}

void TextField::Escape()
{
	isFocus = false;
}
