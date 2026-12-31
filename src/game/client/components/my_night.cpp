#include "my_night.h"

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <cmath>
#include <cstdlib>

namespace
{
	// треугольник: две верхние точки четырёхугольника совпадают
	void Triangle(IGraphics *pGraphics, float Ax, float Ay, float Bx, float By, float Cx, float Cy)
	{
		const IGraphics::CFreeformItem Item(Ax, Ay, Ax, Ay, Bx, By, Cx, Cy);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	}

	void Box(IGraphics *pGraphics, float X, float Y, float W, float H)
	{
		const IGraphics::CQuadItem Item(X, Y, W, H);
		pGraphics->QuadsDrawTL(&Item, 1);
	}

	void Snowman(IGraphics *pGraphics, float X, float Ground, float Scale)
	{
		const float S = Scale;
		// три шара с голубоватой тенью
		const float aBalls[][2] = {{-20.0f, 24.0f}, {-55.0f, 18.0f}, {-83.0f, 13.0f}};
		for(const auto &Ball : aBalls)
		{
			pGraphics->SetColor(0.68f, 0.76f, 0.9f, 1.0f);
			pGraphics->DrawCircle(X, Ground + Ball[0] * S, Ball[1] * S, 32);
			pGraphics->SetColor(0.95f, 0.97f, 1.0f, 1.0f);
			pGraphics->DrawCircle(X - 2.0f * S, Ground + (Ball[0] - 2.0f) * S, (Ball[1] - 2.5f) * S, 32);
		}
		// ветки-руки
		pGraphics->SetColor(0.35f, 0.22f, 0.15f, 1.0f);
		Triangle(pGraphics, X - 40.0f * S, Ground - 74.0f * S, X - 14.0f * S, Ground - 60.0f * S, X - 14.0f * S, Ground - 56.0f * S);
		Triangle(pGraphics, X + 40.0f * S, Ground - 74.0f * S, X + 14.0f * S, Ground - 56.0f * S, X + 14.0f * S, Ground - 60.0f * S);
		// глаза, пуговицы
		pGraphics->SetColor(0.08f, 0.08f, 0.1f, 1.0f);
		pGraphics->DrawCircle(X - 5.0f * S, Ground - 87.0f * S, 2.0f * S, 12);
		pGraphics->DrawCircle(X + 5.0f * S, Ground - 87.0f * S, 2.0f * S, 12);
		pGraphics->DrawCircle(X, Ground - 58.0f * S, 2.5f * S, 12);
		pGraphics->DrawCircle(X, Ground - 48.0f * S, 2.5f * S, 12);
		// нос-морковка
		pGraphics->SetColor(1.0f, 0.5f, 0.1f, 1.0f);
		Triangle(pGraphics, X + 18.0f * S, Ground - 81.0f * S, X, Ground - 85.0f * S, X, Ground - 79.0f * S);
		// шарф и колпак
		pGraphics->SetColor(0.85f, 0.12f, 0.18f, 1.0f);
		Box(pGraphics, X - 13.0f * S, Ground - 74.0f * S, 26.0f * S, 6.0f * S);
		Box(pGraphics, X - 11.0f * S, Ground - 70.0f * S, 7.0f * S, 18.0f * S);
		Triangle(pGraphics, X + 8.0f * S, Ground - 122.0f * S, X - 13.0f * S, Ground - 92.0f * S, X + 13.0f * S, Ground - 92.0f * S);
		pGraphics->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		Box(pGraphics, X - 14.0f * S, Ground - 95.0f * S, 28.0f * S, 5.0f * S);
		pGraphics->DrawCircle(X + 8.0f * S, Ground - 122.0f * S, 4.0f * S, 16);
	}

	void Tree(IGraphics *pGraphics, float X, float Ground, float Scale, float Time)
	{
		const float S = Scale;
		pGraphics->SetColor(0.3f, 0.18f, 0.12f, 1.0f);
		Box(pGraphics, X - 6.0f * S, Ground - 20.0f * S, 12.0f * S, 20.0f * S);
		for(int Tier = 0; Tier < 3; Tier++)
		{
			const float Base = Ground - (18.0f + Tier * 32.0f) * S;
			const float Half = (52.0f - Tier * 12.0f) * S;
			pGraphics->SetColor(0.05f, 0.3f + 0.04f * Tier, 0.24f, 1.0f);
			Triangle(pGraphics, X, Base - 56.0f * S, X - Half, Base, X + Half, Base);
			// мигающая гирлянда
			for(int i = 0; i < 5; i++)
			{
				const float Part = (i - 2) / 2.5f;
				const float Glow = 0.55f + 0.45f * std::sin(Time * 3.0f + i * 1.7f + Tier);
				const float aColors[][3] = {{1.0f, 0.25f, 0.25f}, {1.0f, 0.85f, 0.2f}, {0.3f, 0.7f, 1.0f}};
				const float *pColor = aColors[(i + Tier) % 3];
				pGraphics->SetColor(pColor[0], pColor[1], pColor[2], Glow);
				pGraphics->DrawCircle(X + Part * Half * 0.8f, Base - (8.0f + (1.0f - std::abs(Part)) * 8.0f) * S, 3.0f * S, 10);
			}
		}
		// звезда на макушке
		pGraphics->SetColor(1.0f, 0.9f, 0.35f, 1.0f);
		const float Top = Ground - 138.0f * S;
		Triangle(pGraphics, X, Top - 9.0f * S, X - 8.0f * S, Top + 5.0f * S, X + 8.0f * S, Top + 5.0f * S);
		Triangle(pGraphics, X, Top + 10.0f * S, X - 8.0f * S, Top - 4.0f * S, X + 8.0f * S, Top - 4.0f * S);
	}

	void Winter(IGraphics *pGraphics, float Width, float Height, float Time)
	{
		// сугробы в два ряда
		for(int Row = 0; Row < 2; Row++)
		{
			if(Row == 0)
				pGraphics->SetColor(0.55f, 0.66f, 0.85f, 1.0f);
			else
				pGraphics->SetColor(0.82f, 0.88f, 0.98f, 1.0f);
			for(int i = 0; i <= 8; i++)
				pGraphics->DrawCircle(Width * i / 8.0f + Row * 40.0f, Height + 70.0f + Row * 25.0f - (i % 3) * 14.0f, 130.0f, 64);
			if(Row == 0)
			{
				Tree(pGraphics, Width * 0.09f, Height - 45.0f, 1.1f, Time);
				Tree(pGraphics, Width * 0.20f, Height - 40.0f, 0.75f, Time + 1.0f);
				Tree(pGraphics, Width * 0.90f, Height - 45.0f, 0.95f, Time + 2.0f);
			}
		}
		Snowman(pGraphics, Width * 0.31f, Height - 22.0f, 0.8f);
		Snowman(pGraphics, Width * 0.74f, Height - 30.0f, 1.05f);

		// снегопад: хлопья падают и чуть качаются
		for(int i = 1; i <= 220; i++)
		{
			const float Speed = 18.0f + (i % 7) * 7.0f;
			const float Y = std::fmod(std::fmod(i * 0.7548776f, 1.0f) * Height + Time * Speed, Height);
			const float X = std::fmod(i * 0.6180339f, 1.0f) * Width + std::sin(Time * 0.8f + i) * 12.0f;
			pGraphics->SetColor(1.0f, 1.0f, 1.0f, 0.35f + 0.1f * (i % 5));
			pGraphics->DrawCircle(X, Y, 0.8f + (i % 4) * 0.6f, 8);
		}
	}
}

void CMyNight::OnRender()
{
	// декоративные quad-слои карты закрыли бы небо, поэтому на время ночи прячем их
	const bool Enabled = g_Config.m_ClFxNight || g_Config.m_ClFxWinter;
	if(Enabled && g_Config.m_ClShowQuads)
	{
		g_Config.m_ClShowQuads = 0;
		g_Config.m_ClFxNightHidQuads = 1;
	}
	else if(!Enabled && g_Config.m_ClFxNightHidQuads)
	{
		g_Config.m_ClShowQuads = 1;
		g_Config.m_ClFxNightHidQuads = 0;
	}

	if(!Enabled || g_Config.m_ClOverlayEntities == 100 ||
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
		if(g_Config.m_ClFxWinter) // морозное синее небо
			Graphics()->SetColor(0.03f + 0.17f * Part, 0.07f + 0.30f * Part, 0.17f + 0.40f * Part, 1.0f);
		else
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
	for(int i = 0; i < 6 && !g_Config.m_ClFxWinter; i++)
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

	if(g_Config.m_ClFxWinter)
		Winter(Graphics(), Screen.w, Screen.h, Time);

	Graphics()->QuadsEnd();
}
