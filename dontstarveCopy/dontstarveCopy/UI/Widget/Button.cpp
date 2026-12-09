#include "pch.h"
#include "Button.h"

Button::Button(const wstring& name, const wstring& label, const function<void()>& action)
	: Widget(name)
	, label(label)
	, action(action)
{
}

Button::~Button()
{
}

void Button::render(HDC hdc)
{
	RECT area = GetArea();
	Rectangle(hdc, area.left, area.top, area.right, area.bottom);
	DrawTextW(hdc, label.c_str(), -1, &area, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void Button::Execute(const InputContext& ctx)
{
	if (action == nullptr)
	{
		return;
	}
	action();
}
