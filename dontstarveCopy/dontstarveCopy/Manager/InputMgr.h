#pragma once
#include <vector>
#include "Vec2D.h"

enum class KEY_STATE
{
	KEYDOWN,
	KEYUP,
	PRESS,
	NONE,
};

enum class KEY
{
	LEFT,
	RIGHT,
	UP,
	DOWN,

	Q,
	W,
	E,
	R,
	T,
	Y,
	U,
	I,
	O,
	P,
	A,
	S,
	D,
	F,
	G,
	H,
	J,
	K,
	L,
	Z,
	X,
	C,
	V,
	B,
	N,
	M,

	ALPHA0,		// 윗줄 숫자 0~9, 숫자 패드 아님
	ALPHA1,
	ALPHA2,
	ALPHA3,
	ALPHA4,
	ALPHA5,
	ALPHA6,
	ALPHA7,
	ALPHA8,
	ALPHA9,

	NUMPAD0,	// 숫자 패드 0~9, NumLock이 켜져 있을 때만
	NUMPAD1,
	NUMPAD2,
	NUMPAD3,
	NUMPAD4,
	NUMPAD5,
	NUMPAD6,
	NUMPAD7,
	NUMPAD8,
	NUMPAD9,

	LCONTROL,
	LMENU,		//ALT
	LSHIFT,
	ENTER,
	SPACE,
	ESCAPE,
	TAB,
	CAPITAL,	//CAPSLOCK
	BACK,		//BACKSPACE

	LBUTTON,
	RBUTTON,

	LAST,		// 마지막 키
};

struct tKeyInfo 
{
	KEY_STATE	eState;	// 현재의 상태
	bool		bPrev;	// 이전 프레임의 입력 상태
};

struct MouseInfo
{
	Vec2D pos;
	Vec2D delta;
	int wheel;
};

struct InputContext
{
	MouseInfo mouse;
	vector<tKeyInfo> keys;
};

class InputMgr
{
	SINGLE(InputMgr);

private:
	InputContext context;
	int wheelInput;
	Vec2D previousMousePos;

public:
	void init();
	void update();

	KEY_STATE GetKeyState(KEY eKey)
	{
		return context.keys[(int)eKey].eState;
	}
	void AddMouseWheel(int delta) { wheelInput += delta; }
	int GetMouseWheel() { return context.mouse.wheel; }
};