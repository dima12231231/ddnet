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
		Graphics()->SetColor(0.055f + 0.15f * Part, 0.035f + 0.075f * Part, 0.10f + 0.20f * Part, 1.0f);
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
	// диск: края темнее середины, что даёт ощущение шара
	const float Radius = 40.0f;
	for(int i = 0; i < 10; i++)
	{
		const float Part = i / 9.0f;
		Graphics()->SetColor(0.70f + 0.21f * Part, 0.69f + 0.20f * Part, 0.73f + 0.18f * Part, 1.0f);
		Graphics()->DrawCircle(MoonX - 4.0f * Part, MoonY - 4.0f * Part, Radius - 11.0f * Part, 64);
	}

	// тёмные «моря»: пятна неправильной формы из нескольких кругов (x, y, радиус)
	static const float s_aMaria[][3] = {
		{-14, -14, 9}, {-7, -18, 7}, {-17, -5, 7}, {-9, -8, 6}, {8, -12, 8}, {13, -6, 6},
		{4, -5, 5}, {-20, 9, 6}, {-14, 14, 5}, {17, 8, 6}, {22, -4, 4}, {3, 3, 4}};
	Graphics()->SetColor(0.42f, 0.42f, 0.52f, 0.22f);
	for(const auto &Spot : s_aMaria)
		Graphics()->DrawCircle(MoonX + Spot[0], MoonY + Spot[1], Spot[2], 24);

	// кратеры: тень сверху слева, освещённое дно и край
	static const float s_aCraters[][3] = {
		{6, 20, 6}, {-6, 25, 3}, {20, 18, 3.5f}, {26, 5, 2.5f}, {-27, -3, 3}, {-3, 11, 2.5f},
		{14, -24, 3}, {-23, 21, 2}, {2, -29, 2}, {11, 30, 2}, {-12, 3, 1.5f}, {29, -14, 1.5f}};
	for(const auto &Crater : s_aCraters)
	{
		const float X = MoonX + Crater[0];
		const float Y = MoonY + Crater[1];
		const float Size = Crater[2];
		Graphics()->SetColor(1.0f, 0.99f, 0.96f, 0.6f);
		Graphics()->DrawCircle(X + Size * 0.18f, Y + Size * 0.18f, Size, 20);
		Graphics()->SetColor(0.45f, 0.44f, 0.54f, 0.55f);
		Graphics()->DrawCircle(X - Size * 0.12f, Y - Size * 0.12f, Size * 0.88f, 20);
		Graphics()->SetColor(0.72f, 0.71f, 0.77f, 0.8f);
		Graphics()->DrawCircle(X + Size * 0.12f, Y + Size * 0.12f, Size * 0.65f, 20);
	}

	// мелкая зернистость поверхности
	for(int i = 1; i <= 110; i++)
	{
		const float Angle = i * 2.39996f;
		const float Dist = std::sqrt(i / 110.0f) * (Radius - 2.0f);
		const float Shade = i % 3 == 0 ? 1.0f : 0.45f;
		Graphics()->SetColor(Shade, Shade, Shade + 0.05f, 0.18f);
		Graphics()->DrawCircle(MoonX + std::cos(Angle) * Dist, MoonY + std::sin(Angle) * Dist, 0.6f + (i % 4) * 0.35f, 8);
	}

	// длинные плоские гряды облаков из множества мелких слабых кругов
	for(int i = 0; i < 6; i++)
	{
		const float Span = Screen.w + 500.0f;
		const float X = std::fmod(i * 0.381966f * Span + Time * (3.0f + i), Span) - 250.0f;
		const float Y = Screen.h * (0.62f + 0.075f * (i % 5));
		Graphics()->SetColor(0.36f, 0.22f, 0.52f, 0.07f);
		for(int p = 0; p < 24; p++)
		{
			const float Middle = 1.0f - std::abs(p - 11.5f) / 12.0f;
			Graphics()->DrawCircle(X + (p - 11.5f) * 12.0f, Y - Middle * 16.0f + (p % 3) * 5.0f, 12.0f + 26.0f * Middle, 32);
		}
	}

	Graphics()->QuadsEnd();
}
