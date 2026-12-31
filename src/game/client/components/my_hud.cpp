#include "my_hud.h"

#include <base/str.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <cmath>
#include <ctime>

ColorRGBA CMyHud::Accent(float Alpha)
{
	ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClFxAccentHue / 360.0f, 0.85f, 0.6f));
	Color.a = Alpha;
	return Color;
}

CMyHud::SElement CMyHud::Element(int Index)
{
	const SElement aElements[NUM_ELEMENTS] = {
		{"Скорость", &g_Config.m_ClMyHudSpeed, &g_Config.m_ClMyHudSpeedX, &g_Config.m_ClMyHudSpeedY},
		{"FPS", &g_Config.m_ClMyHudFps, &g_Config.m_ClMyHudFpsX, &g_Config.m_ClMyHudFpsY},
		{"Пинг", &g_Config.m_ClMyHudPing, &g_Config.m_ClMyHudPingX, &g_Config.m_ClMyHudPingY},
		{"Время", &g_Config.m_ClMyHudClock, &g_Config.m_ClMyHudClockX, &g_Config.m_ClMyHudClockY},
		{"Таймер", &g_Config.m_ClMyHudTimer, &g_Config.m_ClMyHudTimerX, &g_Config.m_ClMyHudTimerY},
		{"Сервер", &g_Config.m_ClMyHudServer, &g_Config.m_ClMyHudServerX, &g_Config.m_ClMyHudServerY},
		{"Зрители", &g_Config.m_ClMyHudSpecs, &g_Config.m_ClMyHudSpecsX, &g_Config.m_ClMyHudSpecsY}};
	return aElements[Index];
}

// прячет интерфейс и потом возвращает прежние настройки, даже после перезапуска
void CMyHud::UpdateScreenshotMode()
{
	if(g_Config.m_ClFxShot && !g_Config.m_ClFxShotActive)
	{
		g_Config.m_ClFxShotHud = g_Config.m_ClShowhud;
		g_Config.m_ClFxShotChat = g_Config.m_ClShowChat;
		g_Config.m_ClFxShotNames = g_Config.m_ClNamePlates;
		g_Config.m_ClShowhud = 0;
		g_Config.m_ClShowChat = 0;
		g_Config.m_ClNamePlates = 0;
		g_Config.m_ClFxShotActive = 1;
	}
	else if(!g_Config.m_ClFxShot && g_Config.m_ClFxShotActive)
	{
		g_Config.m_ClShowhud = g_Config.m_ClFxShotHud;
		g_Config.m_ClShowChat = g_Config.m_ClFxShotChat;
		g_Config.m_ClNamePlates = g_Config.m_ClFxShotNames;
		g_Config.m_ClFxShotActive = 0;
	}
}

void CMyHud::UpdateSession()
{
	const bool Online = Client()->State() == IClient::STATE_ONLINE;
	if(Online && !m_WasOnline)
		m_Session = SSession();
	m_WasOnline = Online;
	if(!Online)
		return;

	const float Delta = Client()->RenderFrameTime();
	m_Session.m_Seconds += Delta;
	if(GameClient()->m_Snap.m_pLocalCharacter)
	{
		const float Speed = length(GameClient()->m_PredictedChar.m_Vel) * 50.0f / 32.0f;
		if(Speed > m_Session.m_MaxSpeed)
			m_Session.m_MaxSpeed = Speed;
		m_Session.m_Distance += Speed * Delta;
	}
}

void CMyHud::OnRender()
{
	UpdateScreenshotMode();
	UpdateSession();
	m_FrameTime = m_FrameTime * 0.95f + Client()->RenderFrameTime() * 0.05f;

	if(!g_Config.m_ClShowhud || (Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK))
		return;

	const CUIRect Screen = *Ui()->Screen();
	Ui()->MapScreen();
	const float Size = g_Config.m_ClMyHudSize;
	const float BaseAlpha = g_Config.m_ClMyHudAlpha / 100.0f;
	const float FrameTime = Client()->RenderFrameTime();

	for(int i = 0; i < NUM_ELEMENTS; i++)
	{
		const SElement Item = Element(i);
		// плавное появление и исчезновение за четверть секунды
		m_aFade[i] += *Item.m_pShow ? FrameTime * 4.0f : -FrameTime * 4.0f;
		m_aFade[i] = m_aFade[i] < 0.0f ? 0.0f : (m_aFade[i] > 1.0f ? 1.0f : m_aFade[i]);
		if(m_aFade[i] <= 0.0f)
			continue;
		const float Ease = m_aFade[i] * m_aFade[i] * (3.0f - 2.0f * m_aFade[i]);
		const float Alpha = BaseAlpha * Ease;

		char aText[128];
		float SpeedRatio = 0.0f;
		if(i == 0)
		{
			if(!GameClient()->m_Snap.m_pLocalCharacter)
				continue;
			// скорость в тайлах в секунду
			const float Speed = length(GameClient()->m_PredictedChar.m_Vel) * 50.0f / 32.0f;
			// сглаживаем цифры и дугу, чтобы они не дёргались
			m_ShownSpeed += (Speed - m_ShownSpeed) * (FrameTime * 12.0f < 1.0f ? FrameTime * 12.0f : 1.0f);
			str_format(aText, sizeof(aText), "%.1f т/с", m_ShownSpeed);
			SpeedRatio = m_ShownSpeed / 60.0f < 1.0f ? m_ShownSpeed / 60.0f : 1.0f;
		}
		else if(i == 1)
			str_format(aText, sizeof(aText), "FPS %d", m_FrameTime > 0.0f ? (int)(1.0f / m_FrameTime + 0.5f) : 0);
		else if(i == 2)
		{
			if(!GameClient()->m_Snap.m_pLocalInfo)
				continue;
			str_format(aText, sizeof(aText), "Ping %d", GameClient()->m_Snap.m_pLocalInfo->m_Latency);
		}
		else if(i == 4)
		{
			const CNetObj_GameInfo *pInfo = GameClient()->m_Snap.m_pGameInfoObj;
			if(!pInfo || !(pInfo->m_GameStateFlags & GAMESTATEFLAG_RACETIME))
				continue;
			const float Time = (Client()->GameTick(g_Config.m_ClDummy) + pInfo->m_WarmupTimer) / (float)Client()->GameTickSpeed();
			if(Time < 0.0f)
				continue;
			str_format(aText, sizeof(aText), "%02d:%05.2f", (int)Time / 60, std::fmod(Time, 60.0f));
		}
		else if(i == 5)
		{
			if(Client()->State() != IClient::STATE_ONLINE)
				continue;
			const CServerInfo &Info = Client()->ServerInfo();
			str_format(aText, sizeof(aText), "%s", Info.m_aName);
		}
		else if(i == 6)
		{
			int Num = 0;
			for(const auto *pPlayer : GameClient()->m_Snap.m_apPlayerInfos)
			{
				if(pPlayer && pPlayer->m_Team == TEAM_SPECTATORS)
					Num++;
			}
			str_format(aText, sizeof(aText), "Зрители: %d", Num);
		}
		else
		{
			const std::time_t Now = std::time(nullptr);
			std::strftime(aText, sizeof(aText), "%H:%M", std::localtime(&Now));
		}

		// скорость крупнее остальных элементов
		const float TextSize = i == 0 ? Size * 2.0f : Size;
		const float X = Screen.w * *Item.m_pX / 100.0f;
		// при появлении элемент чуть выезжает снизу
		const float Y = Screen.h * *Item.m_pY / 100.0f + (1.0f - Ease) * 10.0f;
		const float Width = TextRender()->TextWidth(TextSize, aText);

		// фиолетовая рамка и тёмная скруглённая панель
		Graphics()->DrawRect(X - 9.0f, Y - 5.0f, Width + 18.0f, TextSize + 12.0f, Accent(0.6f * Alpha), IGraphics::CORNER_ALL, (TextSize + 12.0f) / 2.0f);
		Graphics()->DrawRect(X - 8.0f, Y - 4.0f, Width + 16.0f, TextSize + 10.0f, ColorRGBA(0.08f, 0.04f, 0.16f, 0.85f * Alpha), IGraphics::CORNER_ALL, (TextSize + 10.0f) / 2.0f);

		if(i == 0)
		{
			// дуга под цифрами заполняется по мере разгона (полная на 60 т/с)
			const vec2 Center(X + Width / 2.0f, Y - TextSize);
			const float Radius = TextSize * 2.6f;
			Graphics()->TextureClear();
			Graphics()->QuadsBegin();
			for(int p = 0; p <= 40; p++)
			{
				const float Part = p / 40.0f;
				const float Angle = 2.25f - Part * 1.36f;
				if(Part <= SpeedRatio)
					Graphics()->SetColor(0.75f, 0.45f, 1.0f, Alpha);
				else
					Graphics()->SetColor(0.3f, 0.2f, 0.5f, 0.6f * Alpha);
				Graphics()->DrawCircle(Center.x + std::cos(Angle) * Radius, Center.y + std::sin(Angle) * Radius, TextSize * 0.12f, 12);
			}
			Graphics()->QuadsEnd();
		}

		TextRender()->TextColor(1.0f, 1.0f, 1.0f, Alpha);
		TextRender()->Text(X, Y, TextSize, aText);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
	}
}
