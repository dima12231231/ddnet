#include "my_notify.h"

#include <base/str.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <generated/protocol.h>

#include <game/client/components/sounds.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <ctime>

ColorRGBA CMyNotify::TypeColor(int Type)
{
	if(Type == 1)
		return ColorRGBA(0.3f, 0.65f, 1.0f, 1.0f);
	if(Type == 2)
		return ColorRGBA(0.35f, 1.0f, 0.55f, 1.0f);
	return color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClFxNotifyHue / 360.0f, 0.85f, 0.65f));
}

const CMyNotify::SEntry &CMyNotify::Get(int Age) const
{
	return m_aEntries[(m_Head - Age + HISTORY) % HISTORY];
}

void CMyNotify::Add(const char *pText)
{
	m_Head = (m_Head + 1) % HISTORY;
	if(m_Num < HISTORY)
		m_Num++;

	SEntry &Entry = m_aEntries[m_Head];
	str_copy(Entry.m_aText, pText, sizeof(Entry.m_aText));
	const std::time_t Now = std::time(nullptr);
	std::strftime(Entry.m_aClock, sizeof(Entry.m_aClock), "%H:%M", std::localtime(&Now));
	Entry.m_Time = Client()->LocalTime();
	if(str_find(pText, "finished in"))
	{
		Entry.m_Type = 2;
		const int LocalId = GameClient()->m_Snap.m_LocalClientId;
		if(LocalId >= 0 && str_startswith(pText, GameClient()->m_aClients[LocalId].m_aName))
			GameClient()->m_MyHud.m_Session.m_Finishes++;
	}
	else if(str_find(pText, "joined the") || str_find(pText, "has left the"))
		Entry.m_Type = 1;
	else
		Entry.m_Type = 0;

	if(g_Config.m_ClFxNotify && g_Config.m_ClFxNotifySound)
		GameClient()->m_Sounds.Play(CSounds::CHN_GUI, SOUND_CHAT_HIGHLIGHT, 1.0f);
}

void CMyNotify::OnRender()
{
	if(!g_Config.m_ClFxNotify || g_Config.m_ClFxShot || (Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK))
		return;

	const CUIRect Screen = *Ui()->Screen();
	Ui()->MapScreen();
	const float Now = Client()->LocalTime();
	const float Life = g_Config.m_ClFxNotifyTime;
	float Y = Screen.h * 0.35f;

	for(int Age = 0; Age < m_Num && Age < 4; Age++)
	{
		const SEntry &Entry = Get(Age);
		const float Passed = Now - Entry.m_Time;
		if(Passed >= Life)
			break;

		// выезжает справа и плавно гаснет
		float In = Passed * 4.0f < 1.0f ? Passed * 4.0f : 1.0f;
		In = 1.0f - (1.0f - In) * (1.0f - In);
		const float Alpha = In * (Life - Passed < 0.5f ? (Life - Passed) * 2.0f : 1.0f);

		char aText[80];
		str_copy(aText, Entry.m_aText, sizeof(aText));
		const float Width = TextRender()->TextWidth(11.0f, aText) + 22.0f;
		const float X = Screen.w - (Width + 8.0f) * In;
		const ColorRGBA Color = TypeColor(Entry.m_Type);

		Graphics()->DrawRect(X, Y, Width, 24.0f, ColorRGBA(0.08f, 0.04f, 0.16f, 0.85f * Alpha), IGraphics::CORNER_ALL, 8.0f);
		Graphics()->DrawRect(X + 5.0f, Y + 5.0f, 3.0f, 14.0f, ColorRGBA(Color.r, Color.g, Color.b, Alpha), IGraphics::CORNER_ALL, 1.5f);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, Alpha);
		TextRender()->Text(X + 14.0f, Y + 6.0f, 11.0f, aText);
		Y += 30.0f;
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}
