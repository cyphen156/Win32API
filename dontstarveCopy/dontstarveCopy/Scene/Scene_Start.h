#pragma once
#include "Scene.h"

/// <summary>
/// BootStrap Scene. 
/// The first scene to be loaded when the game starts. It is responsible for initializing the game and loading resources.
/// </summary>
class Scene_Start : public Scene
{
public:
    Scene_Start();
    ~Scene_Start();

    virtual void update();
    virtual void render(HDC hdc);
    virtual void Enter();
    virtual void Exit();

protected:
    void OnCreate() override;
    void OnDestroy() override;
};