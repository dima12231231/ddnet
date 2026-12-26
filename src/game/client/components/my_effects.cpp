#include "my_effects.h"

#include <base/color.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>

void CMyEffects::OnReset()
{
	for(auto &Trail : m_aTrails)
		Trail.m_Num = 0;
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
	const ColorRGBA Color = s_aThemes[g_Config.m_ClFxTheme];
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
				Graphics()->DrawCircle(Trail.m_aPos[Index].x, Trail.m_aPos[Index].y, 12.0f * Fade, 16);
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
	Graphics()->QuadsEnd();
}
