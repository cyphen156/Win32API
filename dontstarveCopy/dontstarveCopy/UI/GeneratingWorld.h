#pragma once
#include "UI.h"
#include "Sprite.h"

class Texture;

class GeneratingWorld : public UI
{
private:
	Sprite* selectedImage;
	Sprite backgroundImages[(UINT)SceneType::END];

public:
	GeneratingWorld();
	~GeneratingWorld();

	virtual void update();
	virtual void render(HDC hdc);
	void SetBackgroundImage(SceneType type);
};