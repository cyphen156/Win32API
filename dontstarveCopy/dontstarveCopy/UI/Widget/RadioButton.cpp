#include "pch.h"
#include "RadioButton.h"

RadioButton::RadioButton(const wstring& name, const wstring& label, const function<void()>& action)
	: Button(name, label, action)
	, isChecked(false)
{
}

RadioButton::~RadioButton()
{
}

void RadioButton::render(HDC hdc)
{
	RECT area = GetArea();
	RECT markArea = { area.left, area.top, area.left + (area.bottom - area.top), area.bottom };
	DrawTextW(hdc, isChecked ? L"◉" : L"○", -1, &markArea, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	RECT labelArea = { markArea.right, area.top, area.right, area.bottom };
	DrawTextW(hdc, label.c_str(), -1, &labelArea, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}
