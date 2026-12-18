#include "pch.h"
#include "GeneratingWorld.h"
#include "ResourceMgr.h"
#include "PathMgr.h"
#include "UIMgr.h"
#include "Texture.h"

GeneratingWorld::GeneratingWorld()
	: UI(L"GeneratingWorld")
	, selectedImage(nullptr)
	, backgroundImages()
{
	wstring forestPath = PathMgr::GetInst()->GetContentPath();
	forestPath += L"\\Textures\\Screen\\GeneratingWorld\\GeneratingWorld_Forest.png";
	backgroundImages[(UINT)SceneType::FOREST].SetTexture(ResourceMgr::GetInst()->LoadTexture(L"GeneratingWorld_Forest.png", forestPath));
	backgroundImages[(UINT)SceneType::FOREST].GetTransform().parent = &transform;

	wstring cavePath = PathMgr::GetInst()->GetContentPath();
	cavePath += L"\\Textures\\Screen\\GeneratingWorld\\GeneratingWorld_Cave.png";
	backgroundImages[(UINT)SceneType::CAVE].SetTexture(ResourceMgr::GetInst()->LoadTexture(L"GeneratingWorld_Cave.png", cavePath));
	backgroundImages[(UINT)SceneType::CAVE].GetTransform().parent = &transform;
}

GeneratingWorld::~GeneratingWorld()
{
}

void GeneratingWorld::update()
{

}

void GeneratingWorld::render(HDC hdc)
{
	if (selectedImage == nullptr)
	{
		return;
	}

	Texture* imageTexture = selectedImage->GetTexture();
	HDC imageDC = imageTexture->GetDC();
	if (imageDC == nullptr)
	{
		return;
	}
	Transform imageFinal = selectedImage->GetTransform().GetFinalTransform();
	int imageWidth = (int)roundf(imageTexture->Width() * imageFinal.scale.x);
	int imageHeight = (int)roundf(imageTexture->Height() * imageFinal.scale.y);
	int previousStretchMode = SetStretchBltMode(hdc, COLORONCOLOR);
	StretchBlt(hdc, (int)roundf(imageFinal.position.x) - imageWidth / 2, (int)roundf(imageFinal.position.y) - imageHeight / 2, imageWidth, imageHeight,
		imageDC, 0, 0, imageTexture->Width(), imageTexture->Height(), SRCCOPY);
	SetStretchBltMode(hdc, previousStretchMode);
}

void GeneratingWorld::SetBackgroundImage(SceneType type)
{
	selectedImage = nullptr;
	if ((UINT)type >= (UINT)SceneType::END || backgroundImages[(UINT)type].GetTexture() == nullptr)
	{
		return;
	}
	selectedImage = &backgroundImages[(UINT)type];
}
