#include "my_effects.h"

#include <base/color.h>
#include <base/str.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/collision.h>

#include <cmath>

void CMyEffects::OnReset()
{
	for(auto &Trail : m_aTrails)
		Trail.m_Num = 0;
	for(auto &Dot : m_aDots)
		Dot.m_Life = 0.0f;
}

void CMyEffects::SpawnDot(vec2 Pos, vec2 Vel, float Life)
{
	m_aDots[m_NextDot] = {Pos, Vel, Life};
	m_NextDot = (m_NextDot + 1) % MAX_DOTS;
}

void CMyEffects::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	// темы: Dark Neon, Midnight Purple, Cyber Blue, Minimal Black, Clean White
	static const ColorRGBA s_aThemes[] = {
		ColorRGBA(0.1f, 1.0f, 0.7f),
		ColorRGBA(0.6f, 0.3f, 1.0f),
		ColorRGBA(0.1f, 0.6f, 1.0f),
		ColorRGBA(0.05f, 0.05f, 0.05f),
		ColorRGBA(1.0f, 1.0f, 1.0f)};
	const ColorRGBA Color = g_Config.m_ClFxCustomColor ?
					color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClFxHue / 360.0f, 0.9f, 0.6f)) :
					s_aThemes[g_Config.m_ClFxTheme];
	const float FrameTime = Client()->RenderFrameTime();
	const float Now = Client()->LocalTime();
	const float Life = g_Config.m_ClFxTrailLength / 100.0f;

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		STrail &Trail = m_aTrails[i];
		const bool Visible = GameClient()->m_Snap.m_aCharacters[i].m_Active && GameClient()->m_aClients[i].m_Active;
		if(!Visible || (!g_Config.m_ClFxOthers && i != GameClient()->m_Snap.m_LocalClientId))
		{
			Trail.m_Num = 0;
			continue;
		}

		const vec2 Pos = GameClient()->m_aClients[i].m_RenderPos;

		// телепорт или респаун: начинаем след заново
		if(Trail.m_Num > 0 && distance(Trail.m_aPos[Trail.m_Head], Pos) > 200.0f)
			Trail.m_Num = 0;

		// новая точка не чаще 60 раз в секунду
		if(Trail.m_Num == 0 || Now - Trail.m_aTime[Trail.m_Head] >= 1.0f / 60.0f)
		{
			Trail.m_Head = (Trail.m_Head + 1) % TRAIL_POINTS;
			Trail.m_aPos[Trail.m_Head] = Pos;
			Trail.m_aTime[Trail.m_Head] = Now;
			if(Trail.m_Num < TRAIL_POINTS)
				Trail.m_Num++;
		}

		// на земле ли персонаж
		const bool Grounded = Collision()->CheckPoint(Pos.x - 12.0f, Pos.y + 19.0f) || Collision()->CheckPoint(Pos.x + 12.0f, Pos.y + 19.0f);
		const float VelX = GameClient()->m_Snap.m_aCharacters[i].m_Cur.m_VelX / 256.0f;
		if(g_Config.m_ClFxLandDots && Grounded && !m_aGrounded[i])
		{
			for(int d = 0; d < 12; d++)
				SpawnDot(Pos + vec2(0.0f, 14.0f), vec2((d - 5.5f) * 22.0f, -20.0f - (d % 3) * 18.0f), 0.45f);
		}
		m_aGrounded[i] = Grounded;
		m_aRunTimer[i] += FrameTime;
		if(g_Config.m_ClFxMoveDots && Grounded && std::fabs(VelX) > 3.0f && m_aRunTimer[i] >= 0.05f)
		{
			m_aRunTimer[i] = 0.0f;
			SpawnDot(Pos + vec2(0.0f, 14.0f), vec2(VelX > 0.0f ? -50.0f : 50.0f, -35.0f), 0.35f);
		}

		if(g_Config.m_ClFxTrail)
		{
			for(int p = 0; p < Trail.m_Num; p++)
			{
				const int Index = (Trail.m_Head - p + TRAIL_POINTS) % TRAIL_POINTS;
				const float Fade = 1.0f - (Now - Trail.m_aTime[Index]) / Life;
				if(Fade <= 0.0f)
					break;
				// стоящий персонаж не накапливает пятно
				if(distance(Trail.m_aPos[Index], Pos) < 8.0f)
					continue;
				Graphics()->SetColor(Color.r, Color.g, Color.b, 0.35f * Fade);
				const vec2 Point = Trail.m_aPos[Index];
				if(g_Config.m_ClFxTrailStyle == 0) // плавный
					Graphics()->DrawCircle(Point.x, Point.y, 12.0f * Fade, 16);
				else if(g_Config.m_ClFxTrailStyle == 1) // точки
				{
					if(Index % 4 == 0)
						Graphics()->DrawCircle(Point.x, Point.y, 7.0f * Fade, 12);
				}
				else if(p > 0) // линия
				{
					const vec2 Prev = Trail.m_aPos[(Index + 1) % TRAIL_POINTS];
					const vec2 Diff = Point - Prev;
					if(length(Diff) > 0.1f)
					{
						const vec2 Side = normalize(vec2(-Diff.y, Diff.x)) * (5.0f * Fade);
						const IGraphics::CFreeformItem Quad(
							Prev.x + Side.x, Prev.y + Side.y, Prev.x - Side.x, Prev.y - Side.y,
							Point.x + Side.x, Point.y + Side.y, Point.x - Side.x, Point.y - Side.y);
						Graphics()->SetColor(Color.r, Color.g, Color.b, 0.7f * Fade);
						Graphics()->QuadsDrawFreeform(&Quad, 1);
					}
				}
			}
		}

		if(g_Config.m_ClFxGlow)
		{
			// несколько прозрачных кругов дают мягкое свечение
			for(int Ring = 0; Ring < 5; Ring++)
			{
				Graphics()->SetColor(Color.r, Color.g, Color.b, 0.06f);
				Graphics()->DrawCircle(Pos.x, Pos.y, 24.0f + Ring * 6.0f, 32);
			}
		}
	}

	for(auto &Dot : m_aDots)
	{
		if(Dot.m_Life <= 0.0f)
			continue;
		Dot.m_Life -= FrameTime;
		Dot.m_Vel.y += 220.0f * FrameTime;
		Dot.m_Pos += Dot.m_Vel * FrameTime;
		const float Fade = Dot.m_Life > 0.0f ? Dot.m_Life / 0.45f : 0.0f;
		Graphics()->SetColor(Color.r, Color.g, Color.b, 0.8f * Fade);
		Graphics()->DrawCircle(Dot.m_Pos.x, Dot.m_Pos.y, 2.0f + 3.0f * Fade, 8);
	}
	Graphics()->QuadsEnd();

	// метки только над теми, кто и так виден на экране: это не радар
	const int LocalId = GameClient()->m_Snap.m_LocalClientId;
	if(!g_Config.m_ClFxIndicators || LocalId < 0 || !GameClient()->m_Snap.m_aCharacters[LocalId].m_Active)
		return;
	const vec2 Own = GameClient()->m_aClients[LocalId].m_RenderPos;
	const vec2 View = GameClient()->m_Camera.m_Center;
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == LocalId || !GameClient()->m_Snap.m_aCharacters[i].m_Active || !GameClient()->m_aClients[i].m_Active)
			continue;
		const vec2 Pos = GameClient()->m_aClients[i].m_RenderPos;
		if(std::fabs(Pos.x - View.x) > 600.0f || std::fabs(Pos.y - View.y) > 340.0f)
			continue;
		char aText[32];
		str_format(aText, sizeof(aText), "▼ %d т", (int)(distance(Own, Pos) / 32.0f));
		const float Width = TextRender()->TextWidth(14.0f, aText);
		TextRender()->TextColor(Color.r, Color.g, Color.b, 0.9f);
		TextRender()->Text(Pos.x - Width / 2.0f, Pos.y + 26.0f, 14.0f, aText);
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}
