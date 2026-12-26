#include "chat_wheel.h"

#include <base/math.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <algorithm>
#include <cmath>

char *CChatWheel::Message(int Index)
{
	char *apMessages[] = {
		g_Config.m_ClWheelMsg1, g_Config.m_ClWheelMsg2, g_Config.m_ClWheelMsg3, g_Config.m_ClWheelMsg4,
		g_Config.m_ClWheelMsg5, g_Config.m_ClWheelMsg6, g_Config.m_ClWheelMsg7, g_Config.m_ClWheelMsg8};
	return apMessages[Index];
}

void CChatWheel::ConKeyChatWheel(IConsole::IResult *pResult, void *pUserData)
{
	CChatWheel *pSelf = static_cast<CChatWheel *>(pUserData);
	if(pSelf->Client()->State() == IClient::STATE_ONLINE)
		pSelf->m_Active = pResult->GetInteger(0) != 0;
}

void CChatWheel::OnConsoleInit()
{
	Console()->Register("+chatwheel", "", CFGFLAG_CLIENT, ConKeyChatWheel, this, "Open chat wheel");
}

void CChatWheel::OnReset()
{
	m_Active = false;
	m_WasActive = false;
	m_Anim = 0.0f;
}

void CChatWheel::OnRelease()
{
	// открылось меню или консоль: закрываем без отправки
	m_Active = false;
	m_WasActive = false;
}

bool CChatWheel::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!m_Active)
		return false;
	m_Mouse += vec2(x, y);
	if(length(m_Mouse) > 120.0f)
		m_Mouse = normalize(m_Mouse) * 120.0f;
	return true;
}

int CChatWheel::Selected() const
{
	if(length(m_Mouse) < 40.0f)
		return -1;
	const int Num = g_Config.m_ClWheelSectors;
	const float Step = 2.0f * pi / Num;
	float Angle = std::atan2(m_Mouse.y, m_Mouse.x) + pi / 2.0f + Step / 2.0f;
	if(Angle < 0.0f)
		Angle += 2.0f * pi;
	return (int)(Angle / Step) % Num;
}

void CChatWheel::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE)
	{
		OnReset();
		return;
	}

	if(m_Active && !m_WasActive)
		m_Mouse = vec2(0.0f, 0.0f);
	if(!m_Active && m_WasActive)
	{
		const int Index = Selected();
		if(Index >= 0 && Message(Index)[0] != '\0')
			GameClient()->m_Chat.SendChat(0, Message(Index));
	}
	m_WasActive = m_Active;

	const float Delta = Client()->RenderFrameTime() * 8.0f;
	m_Anim = std::clamp(m_Anim + (m_Active ? Delta : -Delta), 0.0f, 1.0f);
	if(m_Anim <= 0.0f)
		return;

	const CUIRect Screen = *Ui()->Screen();
	Ui()->MapScreen();
	const vec2 Center(Screen.w / 2.0f, Screen.h / 2.0f);
	const int Num = g_Config.m_ClWheelSectors;
	const int Current = Selected();

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.08f, 0.04f, 0.16f, 0.8f * m_Anim);
	Graphics()->DrawCircle(Center.x, Center.y, 190.0f * m_Anim, 64);
	for(int i = 0; i < Num; i++)
	{
		const float Angle = 2.0f * pi * i / Num - pi / 2.0f;
		const vec2 Pos = Center + vec2(std::cos(Angle), std::sin(Angle)) * 130.0f * m_Anim;
		if(i == Current)
			Graphics()->SetColor(0.55f, 0.25f, 0.95f, 0.9f * m_Anim);
		else
			Graphics()->SetColor(0.6f, 0.45f, 0.9f, 0.18f * m_Anim);
		Graphics()->DrawCircle(Pos.x, Pos.y, 38.0f * m_Anim, 32);
	}
	Graphics()->QuadsEnd();

	TextRender()->TextColor(1.0f, 1.0f, 1.0f, m_Anim);
	const auto DrawCentered = [&](vec2 Pos, const char *pText, float Size) {
		const float Width = TextRender()->TextWidth(Size, pText);
		TextRender()->Text(Pos.x - Width / 2.0f, Pos.y - Size / 2.0f, Size, pText);
	};
	for(int i = 0; i < Num; i++)
	{
		const float Angle = 2.0f * pi * i / Num - pi / 2.0f;
		const vec2 Pos = Center + vec2(std::cos(Angle), std::sin(Angle)) * 130.0f * m_Anim;
		static const char *s_apIcons[] = {"★", "♥", "?", "!", "▲", "✓", "☺", "●"};
		DrawCentered(Pos - vec2(0.0f, 11.0f), s_apIcons[i], 20.0f);
		DrawCentered(Pos + vec2(0.0f, 12.0f), Message(i), 10.0f);
	}
	DrawCentered(Center, Current >= 0 ? Message(Current) : "×  Отмена", 14.0f);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}
