#include "my_hud.h"

#include <base/str.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <ctime>

CMyHud::SElement CMyHud::Element(int Index)
{
	const SElement aElements[NUM_ELEMENTS] = {
		{"Скорость", &g_Config.m_ClMyHudSpeed, &g_Config.m_ClMyHudSpeedX, &g_Config.m_ClMyHudSpeedY},
		{"FPS", &g_Config.m_ClMyHudFps, &g_Config.m_ClMyHudFpsX, &g_Config.m_ClMyHudFpsY},
		{"Пинг", &g_Config.m_ClMyHudPing, &g_Config.m_ClMyHudPingX, &g_Config.m_ClMyHudPingY},
		{"Время", &g_Config.m_ClMyHudClock, &g_Config.m_ClMyHudClockX, &g_Config.m_ClMyHudClockY}};
	return aElements[Index];
}

void CMyHud::OnRender()
{
	m_FrameTime = m_FrameTime * 0.95f + Client()->RenderFrameTime() * 0.05f;

	if(!g_Config.m_ClShowhud || (Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK))
		return;

	const CUIRect Screen = *Ui()->Screen();
	Ui()->MapScreen();
	const float Size = g_Config.m_ClMyHudSize;
	const float Alpha = g_Config.m_ClMyHudAlpha / 100.0f;

	for(int i = 0; i < NUM_ELEMENTS; i++)
	{
		const SElement Item = Element(i);
		if(!*Item.m_pShow)
			continue;

		char aText[64];
		if(i == 0)
		{
			if(!GameClient()->m_Snap.m_pLocalCharacter)
				continue;
			// скорость в тайлах в секунду
			const float Speed = length(GameClient()->m_PredictedChar.m_Vel) * 50.0f / 32.0f;
			str_format(aText, sizeof(aText), "%.1f т/с", Speed);
		}
		else if(i == 1)
			str_format(aText, sizeof(aText), "FPS %d", m_FrameTime > 0.0f ? (int)(1.0f / m_FrameTime + 0.5f) : 0);
		else if(i == 2)
		{
			if(!GameClient()->m_Snap.m_pLocalInfo)
				continue;
			str_format(aText, sizeof(aText), "Ping %d", GameClient()->m_Snap.m_pLocalInfo->m_Latency);
		}
		else
		{
			const std::time_t Now = std::time(nullptr);
			std::strftime(aText, sizeof(aText), "%H:%M", std::localtime(&Now));
		}

		const float X = Screen.w * *Item.m_pX / 100.0f;
		const float Y = Screen.h * *Item.m_pY / 100.0f;
		const float Width = TextRender()->TextWidth(Size, aText);

		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.45f * Alpha);
		const IGraphics::CQuadItem Panel(X - 5.0f, Y - 3.0f, Width + 10.0f, Size + 8.0f);
		Graphics()->QuadsDrawTL(&Panel, 1);
		Graphics()->QuadsEnd();

		TextRender()->TextColor(1.0f, 1.0f, 1.0f, Alpha);
		TextRender()->Text(X, Y, Size, aText);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}
}
