#pragma once
#include "UI.h"

/// <summary>
/// UI의 기본 단위인 위젯 클래스입니다. 
/// 버튼, 라디오 버튼, 텍스트 필드 등 다양한 UI 요소의 기반이 됩니다.
/// </summary>
class Widget : public UI
{
public:
	Widget(const wstring& name);
	virtual ~Widget();

	virtual void update() {}

	RECT GetArea();
};
