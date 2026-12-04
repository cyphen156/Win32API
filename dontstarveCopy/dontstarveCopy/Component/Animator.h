#pragma once
#include "Vec2D.h"

class Object;
class Animation;
class Texture;

class Animator
{
private:
	map<wstring, Animation*>	m_mapAnimation;
	Animation*				    m_pCurAnimation;
	Object*						m_pOwner;
	bool						m_bRepeat;

public:
	Animator();
	Animator(const Animator& origin);
	~Animator();

	/**
	* CreateAnimation(이름, 프레임 텍스쳐들, 프레임 지속 시간, 오프셋)
	*/
	void CreateAnimation(const wstring& name
		, vector<Texture*> frames
		, float fDuration
		, Vec2D vOffset);
	Animation* FindAnimation(const wstring& name);
	void Play(ObjType objType, const wstring& strName, bool isRepeat, const wstring& dir, int frame = -1);
	bool IsFinish();

	Object* GetOwner() { return m_pOwner; };

	void update();
	void render(HDC hdc);
	friend class Object;
};