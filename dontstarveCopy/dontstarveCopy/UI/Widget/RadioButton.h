#pragma once
#include "Button.h"

// One of a group
// keeping only one checked is the job of the function its owner connected
class RadioButton : public Button
{
private:
	bool isChecked;

public:
	RadioButton(const wstring& name, const wstring& label, const function<void()>& action);
	~RadioButton();

	virtual void render(HDC hdc);

	void SetChecked(bool checked) { isChecked = checked; }
};
