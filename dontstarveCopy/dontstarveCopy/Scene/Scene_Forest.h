#pragma once
#include "Scene.h"

class Scene_Forest :
    public Scene
{
public:
    Scene_Forest();
    ~Scene_Forest();

    virtual void update();
    virtual void render(HDC hdc);
    virtual void Enter();
    virtual void Exit();

private:
    virtual void OnCreate();
    virtual void OnDestroy();
};
