#pragma once
#include "UI.h"
#include "Sprite.h"

class Texture;

class Loading : public UI
{
private:
	Sprite* selectedImage;
	Sprite loadingImages[(UINT)SceneType::END];

public:
	Loading();
	~Loading();

	virtual void update();
	virtual void render(HDC hdc);
	void SetLoadingImage(SceneType type);
	bool FillImage(SceneType type, unsigned int seed);
};
