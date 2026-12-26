#ifndef GAME_CLIENT_COMPONENTS_MY_EFFECTS_H
#define GAME_CLIENT_COMPONENTS_MY_EFFECTS_H

#include <base/vmath.h>

#include <engine/shared/protocol.h>

#include <game/client/component.h>

// Косметические эффекты: след и свечение персонажа.
class CMyEffects : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;
	void OnReset() override;

private:
	static constexpr int TRAIL_POINTS = 64;

	struct STrail
	{
		vec2 m_aPos[TRAIL_POINTS];
		float m_aTime[TRAIL_POINTS];
		int m_Head = 0;
		int m_Num = 0;
	};
	STrail m_aTrails[MAX_CLIENTS];

	// свой простой пул частиц, старые затираются новыми
	static constexpr int MAX_DOTS = 512;
	struct SDot
	{
		vec2 m_Pos;
		vec2 m_Vel;
		float m_Life = 0.0f;
	};
	SDot m_aDots[MAX_DOTS];
	int m_NextDot = 0;
	bool m_aGrounded[MAX_CLIENTS] = {};
	float m_aRunTimer[MAX_CLIENTS] = {};

	void SpawnDot(vec2 Pos, vec2 Vel, float Life);
};

#endif
