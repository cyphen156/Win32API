#include "pch.h"
#include "Widget.h"
#include "UIMgr.h"

Widget::Widget(const wstring& name)
	: UI(name)
{
}

Widget::~Widget()
{
}

RECT Widget::GetArea()
{
	Transform widgetFinal = transform.GetFinalTransform();
	Vec2D canvasResolution = UIMgr::GetInst()->GetCanvasResolution();
	float halfWidth = canvasResolution.x * widgetFinal.scale.x * 0.5f;
	float halfHeight = canvasResolution.y * widgetFinal.scale.y * 0.5f;

	RECT area = {};
	area.left = (LONG)roundf(widgetFinal.position.x - halfWidth);
	area.top = (LONG)roundf(widgetFinal.position.y - halfHeight);
	area.right = (LONG)roundf(widgetFinal.position.x + halfWidth);
	area.bottom = (LONG)roundf(widgetFinal.position.y + halfHeight);
	return area;
}
