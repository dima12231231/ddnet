#ifndef GAME_CLIENT_COMPONENTS_MY_HUD_H
#define GAME_CLIENT_COMPONENTS_MY_HUD_H

#include <base/color.h>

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
	static ColorRGBA Accent(float Alpha); // акцентный цвет клиента

	// статистика с момента подключения к серверу
	struct SSession
	{
		float m_Seconds = 0.0f;
		float m_MaxSpeed = 0.0f; // тайлов в секунду
		float m_Distance = 0.0f; // тайлов
		int m_Finishes = 0;
	};
	SSession m_Session;

	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;

private:
	float m_FrameTime = 0.01f;
	bool m_WasOnline = false;

	void UpdateScreenshotMode();
	void UpdateSession();
	float m_aFade[NUM_ELEMENTS] = {};
	float m_ShownSpeed = 0.0f;
};

#endif
