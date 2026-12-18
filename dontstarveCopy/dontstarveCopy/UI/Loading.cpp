#include "pch.h"
#include "Loading.h"
#include "ResourceMgr.h"
#include "PathMgr.h"
#include "UIMgr.h"
#include "Texture.h"

Loading::Loading()
	: UI(L"Loading")
	, selectedImage(nullptr)
	, loadingImages()
{
}

Loading::~Loading()
{
}

void Loading::update()
{

}

void Loading::render(HDC hdc)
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

void Loading::SetLoadingImage(SceneType type)
{
	selectedImage = nullptr;
	if ((UINT)type >= (UINT)SceneType::END || loadingImages[(UINT)type].GetTexture() == nullptr)
	{
		return;
	}
	selectedImage = &loadingImages[(UINT)type];
}

bool Loading::FillImage(SceneType type, unsigned int seed)
{
	// 씬 타입마다 쓰는 세트, 월드가 없는 시작 화면은 채우지 않음
	wstring setName;
	int imageCount = 0;

	switch (type)
	{
	case SceneType::FOREST:
		setName = L"Forest";
		break;
	case SceneType::CAVE:
		setName = L"Cave";
		break;
	case SceneType::START:
	case SceneType::END:
	default:
		return false;
	}

	wstring setPath = PathMgr::GetInst()->GetContentPath();
	setPath += L"\\Textures\\Screen\\Loading\\" + setName + L"\\";
	WIN32_FIND_DATA findDir;
	HANDLE hFind = FindFirstFile((setPath + L"*.png").c_str(), &findDir);
	if (hFind == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	do
	{
		++imageCount;
	} while (FindNextFile(hFind, &findDir));
	FindClose(hFind);

	wchar_t indexName[8] = {};
	swprintf_s(indexName, L"%03d", (int)(seed % imageCount));
	wstring srcName = L"Loading_" + setName + L"_";
	srcName += indexName;
	srcName += L".png";
	wstring srcPath = setPath + srcName;
	Sprite& sprite = loadingImages[(UINT)type];
	sprite.SetTexture(ResourceMgr::GetInst()->LoadTexture(srcName, srcPath));
	sprite.GetTransform().parent = &transform;

	Image* srcImage = sprite.GetTexture()->GetImage();
	if (srcImage == nullptr)
	{
		return false;
	}
	Vec2D canvasResolution = UIMgr::GetInst()->GetCanvasResolution();
	sprite.GetTransform().scale = Vec2D(canvasResolution.x / srcImage->GetWidth(), canvasResolution.y / srcImage->GetHeight());
	return true;
}
