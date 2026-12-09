#pragma once
#include "Widget.h"

/// <summary>
/// 키 입력으로 글자를 채우는 입력칸 위젯입니다.
/// 클릭되면 포커스를 잡고, 포커스인 동안 타자기처럼 커서 자리에 글자를 넣고 지웁니다.
/// </summary>
/// <remarks>
/// [경고] 포커스가 잡힌 동안 이 클래스는 InputMgr를 우회합니다.
/// update(틱)에서 EventMgr의 이번 프레임 사건 목록을 직접 읽어, 키 사건을 하나씩 들어온 순서대로 처리합니다.
///
/// 이유: 타이핑은 키 사건 하나가 입력 하나로, 순서대로 들어가야 합니다.
/// InputMgr는 키를 프레임 단위 상태로만 정리하고(OS 자동 반복은 거르고, 한 프레임 안의 KEYDOWN은 KEYUP에 덮임),
/// UI에는 마우스 사건만 넘기므로 그 길로는 키 사건을 하나씩 받을 수 없습니다.
/// 키 사건을 UI로 넘기는 일반 라우팅은 InputMgr·UIMgr와 모든 UI의 Execute 약속을 바꾸는 리팩터링이라,
/// 구조를 건드리지 않고 이 위젯 하나에 가둔 한시적 처리입니다. 입력 라우팅이 생기면 걷어 냅니다.
///
/// 주의:
/// - 같은 사건을 InputMgr도 처리하므로, 포커스 중에도 게임 쪽 키 상태는 그대로 바뀝니다.
/// - 사건이 가상 키 코드라 글자도 가상 키 코드로 고릅니다. 대소문자는 가르지 않고 소문자로 넣습니다.
/// - 포커스는 자기 칸 밖 클릭이나 Enter로 놓습니다(Escape). 놓은 뒤 그 프레임의 나머지 사건은 처리하지 않습니다.
/// </remarks>
class TextField : public Widget
{
private:
	wstring text;
	wstring placeholder;	// drawn dimmed while the text is empty
	size_t cursorPosition;	// index of the character after the cursor
	bool isFocus;			// set by a click (Execute), cleared by Escape

public:
	TextField(const wstring& name, const wstring& placeholder);
	~TextField();

	virtual void update();
	virtual void render(HDC hdc);

	void Execute(const InputContext& ctx) override;

	const wstring& GetText() { return text; }
	void SetText(const wstring& text);

private:
	void Escape();
};
