#ifndef GAME_CLIENT_COMPONENTS_CHAT_WHEEL_H
#define GAME_CLIENT_COMPONENTS_CHAT_WHEEL_H

#include <base/vmath.h>

#include <engine/console.h>
#include <engine/input.h>

#include <game/client/component.h>

// Круговое меню быстрых сообщений. Сообщение отправляется только по отпусканию клавиши игроком.
class CChatWheel : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnConsoleInit() override;
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
	void OnRender() override;
	void OnRelease() override;
	void OnReset() override;

	static char *Message(int Index);

private:
	bool m_Active = false;
	bool m_WasActive = false;
	vec2 m_Mouse = vec2(0.0f, 0.0f);
	float m_Anim = 0.0f;

	int Selected() const;
	static void ConKeyChatWheel(IConsole::IResult *pResult, void *pUserData);
};

#endif
