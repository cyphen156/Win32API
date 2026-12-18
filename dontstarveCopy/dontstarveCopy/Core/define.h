#pragma once

#define NOMINMAX

#define SINGLE(type);	public:\
							static type* GetInst()\
							{\
								static type mgr;\
								return &mgr;\
							}\
						private:\
							type();\
							~type();

#define	fDT	TimeMgr::GetInst()->GetfDeltaTime();
#define	DT	TimeMgr::GetInst()->GetDeltaTime();

#define KEY_CHECK(key, state)	InputMgr::GetInst()->GetKeyState(key) == state
#define KEY_PRESS(key)			KEY_CHECK(key, KEY_STATE::PRESS)
#define KEY_DOWN(key)			KEY_CHECK(key, KEY_STATE::KEYDOWN)
#define KEY_UP(key)				KEY_CHECK(key, KEY_STATE::KEYUP)
#define KEY_NONE(key)			KEY_CHECK(key, KEY_STATE::NONE)

#define CLONE(type) type* Clone {return new type(*this);}

#define WSSMALL		16		// 2**4
#define WSREGULAR	512		// 2**9
#define WSLARGE		1024	// 2**10
#define TILESIZE	120		// 120 * 120

enum class GameState
{
	Init,
	Loading,
	Ready,
	Play,
	Pause,

	END
};

enum class SceneType
{
	START = 0,
	FOREST = 1,
	CAVE = 2,

	END
};

enum class ObjType
{
	Environment,
	Player,
	Monster,
	Component,

	END
};

enum class MonsterType
{
	Pigman,
	Spider,

	END
};

enum class BiomeType
{
	Water,
	Grass,
	Forest,
	Savanna,
	Deciduous,
	Marsh,
	Desert,
	MandrakeForest,
	Rocky,
	Cave,
	Fungus,
	FungusRed,
	FungusGreen,
	Sinkhole,
	Mud,
	Underrock,

	END
};

enum class TileType
{
	OceanCoastal,
	OceanSwell,
	OceanRough,
	OceanHazardous,
	Marsh,
	Rocky,
	Savanna,
	Forest,
	Grass,
	Dirt,
	Deciduous,
	DesertDirt,
	Cave,
	Underrock,
	Fungus,
	FungusRed,
	FungusGreen,
	Sinkhole,
	Mud,

	END
};

enum class BRUSH_TYPE
{
	HOLLOW,
	WHITE,

	END
};

enum class PEN_TYPE
{
	RED,
	GREEN,
	BLUE,
	BLACK,
	WHITE,

	END
};

enum class EVENT_TYPE
{
	CREATE_OBJ,
	DELETE_OBJ,
	CREATE_SCENE,	// lParam SceneType, wParam EventCallback*
	CHANGE_SCENE,	// lParam SceneType
	HIT,			// lParam IHittable*, wParam 피해량
	KEY_INPUT,
	MOUSE_MOVE,

	END,
};
