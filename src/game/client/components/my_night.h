#ifndef GAME_CLIENT_COMPONENTS_MY_NIGHT_H
#define GAME_CLIENT_COMPONENTS_MY_NIGHT_H

#include <game/client/component.h>

// Ночное небо с луной и звёздами позади слоёв карты.
class CMyNight : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnRender() override;
};

#endif
