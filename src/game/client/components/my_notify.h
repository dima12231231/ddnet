#ifndef GAME_CLIENT_COMPONENTS_MY_NOTIFY_H
#define GAME_CLIENT_COMPONENTS_MY_NOTIFY_H

#include <base/color.h>

#include <game/client/component.h>

// Центр уведомлений: всплывающие карточки и история событий сервера.
class CMyNotify : public CComponent
{
public:
	static constexpr int HISTORY = 50;

	struct SEntry
	{
		char m_aText[160];
		char m_aClock[8];
		float m_Time;
		int m_Type; // 0 сервер, 1 вход и выход, 2 финиш
	};

	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;

	void Add(const char *pText);
	void Clear() { m_Num = 0; }
	int Num() const { return m_Num; }
	const SEntry &Get(int Age) const; // 0 — самое новое
	static ColorRGBA TypeColor(int Type);

private:
	SEntry m_aEntries[HISTORY] = {};
	int m_Head = 0;
	int m_Num = 0;
};

#endif
