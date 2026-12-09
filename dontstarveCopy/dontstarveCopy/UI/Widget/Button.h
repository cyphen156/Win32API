#pragma once
#include "Widget.h"
#include <functional>

// When pressed, runs the function its owner connected 
// the button doesn't know what it does
class Button : public Widget
{
protected:
	wstring label;				// text drawn on the button
	function<void()> action;	// connected by the owner (nullptr: nothing happens)

public:
	Button(const wstring& name, const wstring& label, const function<void()>& action);
	virtual ~Button();

	virtual void render(HDC hdc);

	void Execute(const InputContext& ctx) override;
};
