#ifndef GAME_CLIENT_COMPONENTS_MY_HUD_H
#define GAME_CLIENT_COMPONENTS_MY_HUD_H

#include <game/client/component.h>

class CMyHud : public CComponent
{
public:
	static constexpr int NUM_ELEMENTS = 7;

	struct SElement
	{
		const char *m_pName;
		int *m_pShow;
		int *m_pX; // позиция в процентах экрана
		int *m_pY;
	};
	static SElement Element(int Index);

	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;

private:
	float m_FrameTime = 0.01f;
	float m_aFade[NUM_ELEMENTS] = {};
	float m_ShownSpeed = 0.0f;
};

#endif
