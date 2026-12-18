#pragma once
#include "UI.h"
#include "Sprite.h"
#include "Widget/RadioButton.h"
#include "Widget/TextField.h"
#include "EventCallback.h"

class Menu : public UI
{
private:
	// UI Elements
	// 1. radio buttons for world type selection
	vector<RadioButton*> worldTypeButtons;
	// 2. text box for seed input
	TextField seedTextField;
	// 3. button for random seed generation
	Button seedRandomizeButton;
	// 4. button for entering the world
	Button enterButton;
	// 5. currently selected element
	Widget* selectedElement;
	// 6. menu background drawn first, a child of the menu at the size of its picture
	Sprite background;
	// 7. scene that receives the world, picked by the radio buttons
	SceneType selectedSceneType;
	// 8. widgets in drawing and hit-test order
	vector<Widget*> widgets;
	// 9. font for the widget text, made again when the canvas scale changes
	HFONT font;
	// 10. shade drawn between the background and the widgets, a child of the menu like the widgets
	Sprite backPanel;
	// 11. callback run when the requested scene creation is done
	EventCallback createSceneCallback;

protected:
	void OnOpen() override;
	void OnClose() override;

public:
	Menu();
	~Menu();

	virtual void update();
	virtual void render(HDC hdc);

	void Execute(const InputContext& ctx) override;

	void Resize() override;

private:
	void OnWorldTypeClicked(SceneType sceneType);
	void OnSeedRandomizeClicked();
	void OnEnterClicked();
	void OnCreateSceneComplete(tEvent request, bool isSucceeded);
};
