#include "my_night.h"

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <cmath>
#include <cstdlib>

void CMyNight::OnRender()
{
	// декоративные quad-слои карты закрыли бы небо, поэтому на время ночи прячем их
	if(g_Config.m_ClFxNight && g_Config.m_ClShowQuads)
	{
		g_Config.m_ClShowQuads = 0;
		g_Config.m_ClFxNightHidQuads = 1;
	}
	else if(!g_Config.m_ClFxNight && g_Config.m_ClFxNightHidQuads)
	{
		g_Config.m_ClShowQuads = 1;
		g_Config.m_ClFxNightHidQuads = 0;
	}

	if(!g_Config.m_ClFxNight || g_Config.m_ClOverlayEntities == 100 ||
		(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK))
		return;

	const CUIRect Screen = *Ui()->Screen();
	Ui()->MapScreen();
	const float Time = Client()->LocalTime();

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();

	// градиент неба: сверху почти чёрный, к низу фиолетовый
	constexpr int BANDS = 48;
	for(int i = 0; i < BANDS; i++)
	{
		const float Part = i / (float)(BANDS - 1);
		Graphics()->SetColor(0.04f + 0.14f * Part, 0.03f + 0.07f * Part, 0.11f + 0.28f * Part, 1.0f);
		const IGraphics::CQuadItem Band(0.0f, Screen.h * i / BANDS, Screen.w, Screen.h / BANDS + 1.0f);
		Graphics()->QuadsDrawTL(&Band, 1);
	}

	// звёзды на постоянных местах, слегка мерцают
	for(int i = 1; i <= 90; i++)
	{
		const float X = std::fmod(i * 0.6180339f, 1.0f) * Screen.w;
		const float Y = std::fmod(i * 0.7548776f, 1.0f) * Screen.h * 0.75f;
		Graphics()->SetColor(0.9f, 0.85f, 1.0f, 0.45f + 0.35f * std::sin(Time * 1.5f + i));
		Graphics()->DrawCircle(X, Y, i % 9 == 0 ? 1.8f : 0.9f, 8);
	}

	// луна с мягким ореолом
	const float MoonX = Screen.w * 0.82f;
	const float MoonY = Screen.h * 0.22f;
	for(int Ring = 6; Ring >= 1; Ring--)
	{
		Graphics()->SetColor(0.65f, 0.5f, 1.0f, 0.05f);
		Graphics()->DrawCircle(MoonX, MoonY, 40.0f + Ring * 11.0f, 48);
	}
	Graphics()->SetColor(0.88f, 0.84f, 1.0f, 1.0f);
	Graphics()->DrawCircle(MoonX, MoonY, 40.0f, 64);
	Graphics()->SetColor(0.72f, 0.66f, 0.92f, 0.7f);
	Graphics()->DrawCircle(MoonX - 13.0f, MoonY - 9.0f, 8.0f, 24);
	Graphics()->DrawCircle(MoonX + 11.0f, MoonY + 13.0f, 11.0f, 24);
	Graphics()->DrawCircle(MoonX + 16.0f, MoonY - 15.0f, 5.0f, 16);

	// облака из полупрозрачных кругов медленно плывут по кругу
	for(int i = 0; i < 7; i++)
	{
		const float Span = Screen.w + 300.0f;
		const float X = std::fmod(i * 0.381966f * Span + Time * (4.0f + i), Span) - 150.0f;
		const float Y = Screen.h * (0.55f + 0.07f * (i % 5));
		Graphics()->SetColor(0.35f, 0.24f, 0.6f, 0.10f);
		for(int p = 0; p < 7; p++)
			Graphics()->DrawCircle(X + (p - 3) * 26.0f, Y - (p % 2) * 14.0f, 34.0f - std::abs(p - 3) * 4.0f, 32);
	}

	Graphics()->QuadsEnd();
}
