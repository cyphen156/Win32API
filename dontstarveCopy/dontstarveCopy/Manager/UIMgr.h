#pragma once
#include "Transform.h"

class UI;
struct InputContext;

class UIMgr
{
	SINGLE(UIMgr);

private:
	vector<UI*> uis;
	UI* focusedUI;
	Transform canvas;
	Vec2D canvasResolution;

public:
	void init();
	void RegisterUI(UI* ui);
	void update();
	void render(HDC hdc);

	void ToggleMap();
	void OpenTargetUI(const wstring& target);
	void CloseTargetUI(const wstring& target);
	void Execute(const InputContext& ctx);
	void Refresh(const wstring& target);
	const Transform& GetCanvas() { return canvas; }
	Vec2D GetCanvasResolution() { return canvasResolution; }
	Vec2D GetWindowResolution() { return canvas.scale * canvasResolution; }
};
