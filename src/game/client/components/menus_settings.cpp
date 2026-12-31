/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus.h"

#include <base/dbg.h>
#include <base/io.h>
#include <base/color.h>
#include <base/math.h>
#include <base/str.h>

#include <engine/keys.h>
#include <engine/storage.h>

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/components/menu_background.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>
#include <map>

void CMenus::SetNeedSendInfo()
{
	if(m_Dummy)
		m_NeedSendDummyinfo = true;
	else
		m_NeedSendinfo = true;
}

void CMenus::RenderSettings(CUIRect MainView)
{
	// render background
	CUIRect Button, TabBar, RestartBar;
	MainView.VSplitRight(120.0f, &MainView, &TabBar);
	MainView.Draw(ms_ColorTabbarActive, IGraphics::CORNER_B, 10.0f);
	MainView.Margin(20.0f, &MainView);

	const bool NeedRestart = m_NeedRestartGraphics || m_NeedRestartSound || m_NeedRestartUpdate;
	if(NeedRestart)
	{
		MainView.HSplitBottom(20.0f, &MainView, &RestartBar);
		MainView.HSplitBottom(10.0f, &MainView, nullptr);
	}

	TabBar.HSplitTop(50.0f, &Button, &TabBar);
	Button.Draw(ms_ColorTabbarActive, IGraphics::CORNER_BR, 10.0f);

	const char *apTabs[SETTINGS_LENGTH] = {
		Localize("Language"),
		Localize("General"),
		Localize("Player"),
		Client()->IsSixup() ? "Tee 0.7" : Localize("Tee"),
		Localize("Appearance"),
		Localize("Controls"),
		Localize("Graphics"),
		Localize("Sound"),
		Localize("DDNet"),
		Localize("Assets"),
		Localize("Credits"),
		"Customization Hub"};
	static CButtonContainer s_aTabButtons[SETTINGS_LENGTH];

	for(int i = 0; i < SETTINGS_LENGTH; i++)
	{
		TabBar.HSplitTop(10.0f, nullptr, &TabBar);
		TabBar.HSplitTop(26.0f, &Button, &TabBar);
		if(DoButton_MenuTab(&s_aTabButtons[i], apTabs[i], g_Config.m_UiSettingsPage == i, &Button, IGraphics::CORNER_R, &m_aAnimatorsSettingsTab[i]))
			g_Config.m_UiSettingsPage = i;
	}

	if(g_Config.m_UiSettingsPage == SETTINGS_LANGUAGE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_LANGUAGE);
		RenderLanguageSettings(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_GENERAL)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GENERAL);
		RenderSettingsGeneral(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_PLAYER)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_PLAYER);
		RenderSettingsPlayer(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_TEE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_TEE);
		if(Client()->IsSixup())
			RenderSettingsTee7(MainView);
		else
			RenderSettingsTee(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_APPEARANCE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_APPEARANCE);
		RenderSettingsAppearance(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_CONTROLS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CONTROLS);
		m_MenusSettingsControls.Render(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_GRAPHICS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GRAPHICS);
		RenderSettingsGraphics(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_SOUND)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_SOUND);
		RenderSettingsSound(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_DDNET)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_DDNET);
		RenderSettingsDDNet(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_ASSETS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_ASSETS);
		RenderSettingsAssets(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_CREDITS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CREDITS);
		RenderSettingsCredits(MainView);
	}
	else if(g_Config.m_UiSettingsPage == SETTINGS_MY_CLIENT)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_DDNET);
		RenderSettingsMyClient(MainView);
	}
	else
	{
		dbg_assert_failed("ui_settings_page invalid");
	}

	if(NeedRestart)
	{
		CUIRect RestartWarning, RestartButton;
		RestartBar.VSplitRight(125.0f, &RestartWarning, &RestartButton);
		RestartWarning.VSplitRight(10.0f, &RestartWarning, nullptr);
		if(m_NeedRestartUpdate)
		{
			TextRender()->TextColor(1.0f, 0.4f, 0.4f, 1.0f);
			Ui()->DoLabel(&RestartWarning, Localize("DDNet Client needs to be restarted to complete update!"), 14.0f, TEXTALIGN_ML);
			TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
		}
		else
		{
			Ui()->DoLabel(&RestartWarning, Localize("You must restart the game for all settings to take effect."), 14.0f, TEXTALIGN_ML);
		}

		static CButtonContainer s_RestartButton;
		if(DoButton_Menu(&s_RestartButton, Localize("Restart"), 0, &RestartButton))
		{
			if(Client()->State() == IClient::STATE_ONLINE || GameClient()->Editor()->HasUnsavedData())
			{
				m_Popup = POPUP_RESTART;
			}
			else
			{
				Client()->Restart();
			}
		}
	}
}

// профили: наши настройки в отдельном файле, чужие команды из него не выполняются
namespace
{
	struct SProfileInt
	{
		int *m_pValue;
		int m_Min;
		int m_Max;
		int m_Default;
		int m_Page;
	};
	const SProfileInt PROFILE_INTS[] = {
		{&g_Config.m_ClFxWinter, 0, 1, 0, 5},
		{&g_Config.m_ClFxAccentHue, 0, 360, 270, 11},
		{&g_Config.m_ClFxNotify, 0, 1, 1, 7},
		{&g_Config.m_ClFxNotifySound, 0, 1, 0, 7},
		{&g_Config.m_ClFxNotifyTime, 2, 15, 5, 7},
		{&g_Config.m_ClFxNotifyHue, 0, 360, 270, 7},
		{&g_Config.m_ClFxNight, 0, 1, 0, 5},
		{&g_Config.m_ClFxTrail, 0, 1, 1, 0},
		{&g_Config.m_ClFxTrailLength, 10, 100, 40, 0},
		{&g_Config.m_ClFxGlow, 0, 1, 1, 0},
		{&g_Config.m_ClFxOthers, 0, 1, 0, 0},
		{&g_Config.m_ClFxTheme, 0, 4, 0, 0},
		{&g_Config.m_ClFxMoveDots, 0, 1, 1, 0},
		{&g_Config.m_ClFxLandDots, 0, 1, 1, 0},
		{&g_Config.m_ClFxTrailStyle, 0, 2, 0, 0},
		{&g_Config.m_ClFxCustomColor, 0, 1, 0, 0},
		{&g_Config.m_ClFxHue, 0, 360, 270, 0},
		{&g_Config.m_ClFxChat, 0, 1, 1, 3},
		{&g_Config.m_ClFxIndicators, 0, 1, 0, 0},
		{&g_Config.m_ClWheelSectors, 4, 8, 8, 1},
		{&g_Config.m_ClMyHudSize, 8, 30, 12, 2},
		{&g_Config.m_ClMyHudAlpha, 20, 100, 100, 2},
		{&g_Config.m_ClMyHudSpeed, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudSpeedX, 0, 95, 47, 2},
		{&g_Config.m_ClMyHudSpeedY, 0, 95, 90, 2},
		{&g_Config.m_ClMyHudFps, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudFpsX, 0, 95, 2, 2},
		{&g_Config.m_ClMyHudFpsY, 0, 95, 3, 2},
		{&g_Config.m_ClMyHudPing, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudPingX, 0, 95, 2, 2},
		{&g_Config.m_ClMyHudPingY, 0, 95, 9, 2},
		{&g_Config.m_ClMyHudClock, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudClockX, 0, 95, 2, 2},
		{&g_Config.m_ClMyHudClockY, 0, 95, 15, 2},
		{&g_Config.m_ClMyHudTimer, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudTimerX, 0, 95, 68, 2},
		{&g_Config.m_ClMyHudTimerY, 0, 95, 92, 2},
		{&g_Config.m_ClMyHudServer, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudServerX, 0, 95, 68, 2},
		{&g_Config.m_ClMyHudServerY, 0, 95, 3, 2},
		{&g_Config.m_ClMyHudSpecs, 0, 1, 1, 2},
		{&g_Config.m_ClMyHudSpecsX, 0, 95, 82, 2},
		{&g_Config.m_ClMyHudSpecsY, 0, 95, 12, 2},
		{&g_Config.m_ClDyncam, 0, 1, 0, 5},
		{&g_Config.m_ClDyncamSmoothness, 0, 100, 0, 5},
		{&g_Config.m_ClSmoothZoomTime, 0, 5000, 250, 5},
		{&g_Config.m_ClDefaultZoom, 0, 20, 10, 5},};

	struct SProfile
	{
		int m_Magic;
		int m_aValues[sizeof(PROFILE_INTS) / sizeof(PROFILE_INTS[0])];
		unsigned m_UiColor;
		unsigned m_ChatColor;
		char m_aaMessages[8][128];
	};
	constexpr int PROFILE_MAGIC = 0x4D590006;
}

void CMenus::RenderSettingsMyClient(CUIRect MainView)
{
	CUIRect Line, Button, Label;
	const auto NextLine = [&]() {
		MainView.HSplitTop(24.0f, &Line, &MainView);
		MainView.HSplitTop(6.0f, nullptr, &MainView);
	};

	static int s_Page = 0;
	static const char *s_apPages[] = {"Эффекты", "Chat Wheel", "HUD и темы", "Чат", "Visual Lab", "Камера", "Профили", "Уведомления", "Пресеты", "Сессия", "Карта", "Темы", "Действия", "Звук"};
	// клик определяем по моменту нажатия кнопки мыши
	static bool s_WasDown = false;
	const bool Down = Ui()->MouseButton(0);
	const bool Clicked = Down && !s_WasDown;
	s_WasDown = Down;

	// переключатель с плавно бегающим кружком
	static std::map<const int *, float> s_Anim;
	const auto Toggle = [&](int *pValue, const char *pName, const CUIRect &Row) {
		if(Clicked && Ui()->MouseInside(&Row))
			*pValue ^= 1;
		float &Anim = s_Anim.try_emplace(pValue, (float)*pValue).first->second;
		const float Step = Client()->RenderFrameTime() * 8.0f;
		Anim = std::clamp(Anim + (*pValue ? Step : -Step), 0.0f, 1.0f);

		CUIRect Text, Switch;
		Row.VSplitRight(40.0f, &Text, &Switch);
		Switch.HMargin(3.0f, &Switch);
		Ui()->DoLabel(&Text, pName, 13.0f, TEXTALIGN_ML);
		Switch.Draw(*pValue || Anim > 0.5f ? CMyHud::Accent(0.95f) : ColorRGBA(0.3f, 0.27f, 0.4f, 0.95f), IGraphics::CORNER_ALL, Switch.h / 2.0f);
		CUIRect Knob = {Switch.x + 2.0f + Anim * (Switch.w - Switch.h), Switch.y + 2.0f, Switch.h - 4.0f, Switch.h - 4.0f};
		Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f), IGraphics::CORNER_ALL, Knob.h / 2.0f);
	};

	// кнопки в фиолетовом стиле
	const auto PurpleButton = [&](const void *, const char *pText, int Checked, const CUIRect *pRect) {
		const bool Hovered = Ui()->MouseInside(pRect);
		const float Alpha = Checked ? 0.95f : (Hovered ? 0.6f : 0.3f);
		pRect->Draw(CMyHud::Accent(Alpha), IGraphics::CORNER_ALL, 7.0f);
		Ui()->DoLabel(pRect, pText, 12.0f, TEXTALIGN_MC);
		return Clicked && Hovered;
	};

	// боковое меню
	CUIRect Side;
	MainView.VSplitLeft(140.0f, &Side, &MainView);
	MainView.VSplitLeft(12.0f, nullptr, &MainView);
	Side.Draw(ColorRGBA(0.08f, 0.04f, 0.16f, 0.8f), IGraphics::CORNER_ALL, 10.0f);
	Side.Margin(8.0f, &Side);
	for(int i = 0; i < 14; i++)
	{
		Side.HSplitTop(21.0f, &Button, &Side);
		Side.HSplitTop(2.0f, nullptr, &Side);
		if(Clicked && Ui()->MouseInside(&Button))
			s_Page = i;
		if(s_Page == i || Ui()->MouseInside(&Button))
			Button.Draw(CMyHud::Accent(s_Page == i ? 0.8f : 0.3f), IGraphics::CORNER_ALL, 8.0f);
		Ui()->DoLabel(&Button, s_apPages[i], 13.0f, TEXTALIGN_MC);
	}

	// поиск и сброс текущего раздела
	static CLineInputBuffered<64> s_Search;
	Side.HSplitTop(22.0f, &Button, &Side);
	Ui()->DoLabel(&Button, "Поиск:", 12.0f, TEXTALIGN_ML);
	Side.HSplitTop(24.0f, &Button, &Side);
	Ui()->DoEditBox(&s_Search, &Button, 12.0f);
	Side.HSplitTop(10.0f, nullptr, &Side);
	static CButtonContainer s_SectionReset;
	Side.HSplitTop(26.0f, &Button, &Side);
	if(PurpleButton(&s_SectionReset, "Сбросить раздел", 0, &Button))
	{
		// Visual Lab меняет те же настройки, что и раздел эффектов
		const int Page = s_Page == 4 ? 0 : s_Page;
		for(const auto &Entry : PROFILE_INTS)
		{
			if(Entry.m_Page == Page)
				*Entry.m_pValue = Entry.m_Default;
		}
	}

	if(!s_Search.IsEmpty())
	{
		static const struct
		{
			const char *m_pName;
			int m_Page;
		} s_aFound[] = {
			{"След за персонажем", 0}, {"Свечение персонажа", 0}, {"Частицы при беге и приземлении", 0},
			{"Цветовая тема эффектов", 0}, {"Расстояние до игроков", 0}, {"Сообщения Chat Wheel", 1},
			{"Клавиша Chat Wheel", 1}, {"Спидометр и FPS", 2}, {"Пинг, время, таймер", 2},
			{"Тема меню", 2}, {"Фон чата и цветные ники", 3}, {"Предпросмотр эффектов", 4},
			{"Камера и зум", 5}, {"Уведомления, звук и история", 7}, {"Пресеты HUD и эффектов", 8}, {"Статистика и режим скриншотов", 9}, {"Заметки и избранная карта", 10}, {"Редактор темы и акцентный цвет", 11}, {"Быстрые действия и клавиши", 12}, {"Звук и громкость", 13}, {"Ночь, луна и звёзды", 5}, {"Зима, снег и снеговики", 5}, {"Сохранить или загрузить профиль", 6}};
		static CButtonContainer s_aFoundButtons[sizeof(s_aFound) / sizeof(s_aFound[0])];
		int Shown = 0;
		for(size_t i = 0; i < sizeof(s_aFound) / sizeof(s_aFound[0]); i++)
		{
			if(!str_utf8_find_nocase(s_aFound[i].m_pName, s_Search.GetString()))
				continue;
			NextLine();
			Shown++;
			if(PurpleButton(&s_aFoundButtons[i], s_aFound[i].m_pName, 0, &Line))
			{
				s_Page = s_aFound[i].m_Page;
				s_Search.Clear();
			}
		}
		if(Shown == 0)
		{
			NextLine();
			Ui()->DoLabel(&Line, "Ничего не найдено", 14.0f, TEXTALIGN_ML);
		}
		return;
	}

	if(s_Page == 5)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Камера", 20.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_ClDyncam, "Динамическая камера", Button);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_ClFxNight, "Ночь: луна и звёзды", Button);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_ClFxWinter, "Новогодняя зима", Button);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClDyncamSmoothness, &g_Config.m_ClDyncamSmoothness, &Line, "Плавность камеры", 0, 100);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClSmoothZoomTime, &g_Config.m_ClSmoothZoomTime, &Line, "Плавность зума, мс", 0, 1000);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClDefaultZoom, &g_Config.m_ClDefaultZoom, &Line, "Зум по умолчанию", 0, 20);
		return;
	}

	if(s_Page == 6)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Профили", 20.0f, TEXTALIGN_ML);

		static CButtonContainer s_aSaveButtons[3], s_aLoadButtons[3];
		static char s_aStatus[64] = "";
		for(int Slot = 0; Slot < 3; Slot++)
		{
			char aName[32], aFile[32];
			str_format(aName, sizeof(aName), "Профиль %d", Slot + 1);
			str_format(aFile, sizeof(aFile), "myprofile%d.bin", Slot + 1);

			NextLine();
			Line.VSplitLeft(100.0f, &Label, &Line);
			Ui()->DoLabel(&Label, aName, 14.0f, TEXTALIGN_ML);
			Line.VSplitLeft(120.0f, &Button, &Line);
			if(PurpleButton(&s_aSaveButtons[Slot], "Сохранить", 0, &Button))
			{
				SProfile Profile = {};
				Profile.m_Magic = PROFILE_MAGIC;
				int Index = 0;
				for(const auto &Entry : PROFILE_INTS)
					Profile.m_aValues[Index++] = *Entry.m_pValue;
				Profile.m_UiColor = g_Config.m_UiColor;
				Profile.m_ChatColor = g_Config.m_ClChatBackgroundColor;
				for(int i = 0; i < 8; i++)
					str_copy(Profile.m_aaMessages[i], CChatWheel::Message(i), sizeof(Profile.m_aaMessages[i]));

				IOHANDLE File = Storage()->OpenFile(aFile, IOFLAG_WRITE, IStorage::TYPE_SAVE);
				if(File)
				{
					io_write(File, &Profile, sizeof(Profile));
					io_close(File);
				}
				str_format(s_aStatus, sizeof(s_aStatus), File ? "%s сохранён" : "%s: ошибка записи", aName);
			}
			Line.VSplitLeft(8.0f, nullptr, &Line);
			Line.VSplitLeft(120.0f, &Button, &Line);
			if(PurpleButton(&s_aLoadButtons[Slot], "Загрузить", 0, &Button))
			{
				SProfile Profile = {};
				bool Ok = false;
				IOHANDLE File = Storage()->OpenFile(aFile, IOFLAG_READ, IStorage::TYPE_SAVE);
				if(File)
				{
					Ok = io_read(File, &Profile, sizeof(Profile)) == sizeof(Profile) && Profile.m_Magic == PROFILE_MAGIC;
					io_close(File);
				}
				if(Ok)
				{
					int Index = 0;
					for(const auto &Entry : PROFILE_INTS)
						*Entry.m_pValue = std::clamp(Profile.m_aValues[Index++], Entry.m_Min, Entry.m_Max);
					g_Config.m_UiColor = Profile.m_UiColor;
					g_Config.m_ClChatBackgroundColor = Profile.m_ChatColor;
					for(int i = 0; i < 8; i++)
					{
						Profile.m_aaMessages[i][127] = '\0';
						str_copy(CChatWheel::Message(i), Profile.m_aaMessages[i], 128);
					}
				}
				str_format(s_aStatus, sizeof(s_aStatus), Ok ? "%s загружен" : "%s пуст или не читается", aName);
			}
		}
		NextLine();
		Ui()->DoLabel(&Line, s_aStatus, 14.0f, TEXTALIGN_ML);
		return;
	}

	if(s_Page == 9)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Текущая сессия", 20.0f, TEXTALIGN_ML);
		const CMyHud::SSession &Session = GameClient()->m_MyHud.m_Session;
		char aaRows[4][64];
		str_format(aaRows[0], sizeof(aaRows[0]), "Время на сервере: %d мин %02d с", (int)Session.m_Seconds / 60, (int)Session.m_Seconds % 60);
		str_format(aaRows[1], sizeof(aaRows[1]), "Максимальная скорость: %.1f т/с", Session.m_MaxSpeed);
		str_format(aaRows[2], sizeof(aaRows[2]), "Пройдено: %d тайлов", (int)Session.m_Distance);
		str_format(aaRows[3], sizeof(aaRows[3]), "Ваших финишей: %d", Session.m_Finishes);
		for(const auto &aRow : aaRows)
		{
			NextLine();
			Ui()->DoLabel(&Line, aRow, 14.0f, TEXTALIGN_ML);
		}

		NextLine();
		Ui()->DoLabel(&Line, "Режим скриншотов", 20.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_ClFxShot, "Скрыть HUD, чат и ники", Button);
		NextLine();
		Ui()->DoLabel(&Line, "Закройте меню и сделайте снимок. Потом выключите режим здесь.", 12.0f, TEXTALIGN_ML);
		return;
	}

	if(s_Page == 11)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Theme Studio", 20.0f, TEXTALIGN_ML);

		NextLine();
		Line.VSplitRight(30.0f, &Line, &Label);
		Ui()->DoScrollbarOption(&g_Config.m_ClFxAccentHue, &g_Config.m_ClFxAccentHue, &Line, "Акцент клиента", 0, 360);
		Label.Draw(CMyHud::Accent(1.0f), IGraphics::CORNER_ALL, 6.0f);

		// редактор цвета меню и фона чата: оттенок, насыщенность, яркость, прозрачность
		static const char *s_apParts[] = {"Оттенок", "Насыщенность", "Яркость", "Непрозрачность"};
		static int s_aaValues[2][4];
		unsigned *apColors[] = {&g_Config.m_UiColor, &g_Config.m_ClChatBackgroundColor};
		const char *apTitles[] = {"Цвет меню", "Фон чата"};
		for(int c = 0; c < 2; c++)
		{
			NextLine();
			Ui()->DoLabel(&Line, apTitles[c], 16.0f, TEXTALIGN_ML);
			const ColorHSLA Old(*apColors[c], true);
			const float aOld[] = {Old.h, Old.s, Old.l, Old.a};
			bool Changed = false;
			for(int i = 0; i < 4; i++)
			{
				s_aaValues[c][i] = (int)(aOld[i] * 100.0f + 0.5f);
				const int Before = s_aaValues[c][i];
				NextLine();
				Ui()->DoScrollbarOption(&s_aaValues[c][i], &s_aaValues[c][i], &Line, s_apParts[i], 0, 100);
				Changed |= Before != s_aaValues[c][i];
			}
			if(Changed)
				*apColors[c] = ColorHSLA(s_aaValues[c][0] / 100.0f, s_aaValues[c][1] / 100.0f, s_aaValues[c][2] / 100.0f, s_aaValues[c][3] / 100.0f).Pack(true);
		}
		return;
	}

	if(s_Page == 12)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Quick Actions", 20.0f, TEXTALIGN_ML);

		struct SAction
		{
			const char *m_pName;
			int *m_pValue;
			const char *m_pBind;
			int m_Key;
			const char *m_pKeyName;
		};
		const SAction aActions[] = {
			{"Ночь", &g_Config.m_ClFxNight, "toggle cl_fx_night 0 1", KEY_KP_1, "Num 1"},
			{"Режим скриншотов", &g_Config.m_ClFxShot, "toggle cl_fx_shot 0 1", KEY_KP_2, "Num 2"},
			{"След", &g_Config.m_ClFxTrail, "toggle cl_fx_trail 0 1", KEY_KP_3, "Num 3"},
			{"Свечение", &g_Config.m_ClFxGlow, "toggle cl_fx_glow 0 1", KEY_KP_4, "Num 4"},
			{"Уведомления", &g_Config.m_ClFxNotify, "toggle cl_fx_notify 0 1", KEY_KP_5, "Num 5"},
			{"HUD игры", &g_Config.m_ClShowhud, "toggle cl_showhud 0 1", KEY_KP_6, "Num 6"}};
		static CButtonContainer s_aBindButtons[6];
		static char s_aStatus[96] = "";
		for(int i = 0; i < 6; i++)
		{
			NextLine();
			Line.VSplitLeft(250.0f, &Button, &Line);
			Toggle(aActions[i].m_pValue, aActions[i].m_pName, Button);
			Line.VSplitLeft(20.0f, nullptr, &Line);
			Line.VSplitLeft(150.0f, &Button, &Line);
			char aText[48];
			str_format(aText, sizeof(aText), "Клавиша %s", aActions[i].m_pKeyName);
			if(PurpleButton(&s_aBindButtons[i], aText, 0, &Button))
			{
				GameClient()->m_Binds.Bind(aActions[i].m_Key, aActions[i].m_pBind);
				str_format(s_aStatus, sizeof(s_aStatus), "%s: назначено на %s", aActions[i].m_pName, aActions[i].m_pKeyName);
			}
		}
		NextLine();
		Ui()->DoLabel(&Line, s_aStatus, 14.0f, TEXTALIGN_ML);
		return;
	}

	if(s_Page == 13)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Звук", 20.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_SndEnable, "Звук в игре", Button);

		const struct
		{
			const char *m_pName;
			int *m_pValue;
		} aVolumes[] = {
			{"Общая громкость", &g_Config.m_SndVolume}, {"Игра", &g_Config.m_SndGameVolume},
			{"Чат", &g_Config.m_SndChatVolume}, {"Звуки карты", &g_Config.m_SndMapVolume}};
		for(const auto &Volume : aVolumes)
		{
			NextLine();
			Ui()->DoScrollbarOption(Volume.m_pValue, Volume.m_pValue, &Line, Volume.m_pName, 0, 100);
		}

		const struct
		{
			const char *m_pName;
			int *m_pValue;
		} aSwitches[] = {
			{"Выстрелы", &g_Config.m_SndGun}, {"Долгий крик во фризе", &g_Config.m_SndLongPain},
			{"Обычный чат", &g_Config.m_SndChat}, {"Командный чат", &g_Config.m_SndTeamChat},
			{"Сообщения сервера", &g_Config.m_SndServerMessage}, {"Упоминания", &g_Config.m_SndHighlight},
			{"Тишина в фоне", &g_Config.m_SndNonactiveMute}};
		for(const auto &Switch : aSwitches)
		{
			NextLine();
			Line.VSplitLeft(300.0f, &Button, nullptr);
			Toggle(Switch.m_pValue, Switch.m_pName, Button);
		}
		return;
	}

	if(s_Page == 10)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Карта", 20.0f, TEXTALIGN_ML);
		if(Client()->State() != IClient::STATE_ONLINE)
		{
			NextLine();
			Ui()->DoLabel(&Line, "Зайдите на сервер, чтобы увидеть карту.", 14.0f, TEXTALIGN_ML);
			return;
		}

		static char s_aLoadedMap[128] = "";
		static char s_aFile[160] = "";
		static int s_Favorite = 0;
		static CLineInputBuffered<256> s_Note;
		static char s_aStatus[64] = "";

		const char *pMap = Client()->ServerInfo().m_aMap;
		if(str_comp(pMap, s_aLoadedMap) != 0)
		{
			// новая карта: читаем её заметку
			str_copy(s_aLoadedMap, pMap, sizeof(s_aLoadedMap));
			char aSafe[128];
			str_copy(aSafe, pMap, sizeof(aSafe));
			for(char *p = aSafe; *p; p++)
			{
				if(*p == '/' || *p == '\\' || *p == ':')
					*p = '_';
			}
			str_format(s_aFile, sizeof(s_aFile), "mymap_%s.txt", aSafe);
			s_Favorite = 0;
			s_Note.Clear();
			s_aStatus[0] = '\0';
			IOHANDLE File = Storage()->OpenFile(s_aFile, IOFLAG_READ, IStorage::TYPE_SAVE);
			if(File)
			{
				char aData[258] = {};
				const unsigned Size = io_read(File, aData, sizeof(aData) - 1);
				io_close(File);
				if(Size > 0)
				{
					s_Favorite = aData[0] == '1';
					s_Note.Set(aData + 1);
				}
			}
		}

		char aTitle[160];
		str_format(aTitle, sizeof(aTitle), "%s%s", s_Favorite ? "★ " : "", pMap);
		NextLine();
		Ui()->DoLabel(&Line, aTitle, 16.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&s_Favorite, "Избранная карта", Button);
		NextLine();
		Ui()->DoLabel(&Line, "Заметка:", 14.0f, TEXTALIGN_ML);
		NextLine();
		Ui()->DoEditBox(&s_Note, &Line, 14.0f);

		static CButtonContainer s_SaveNote;
		NextLine();
		Line.VSplitLeft(150.0f, &Button, nullptr);
		if(PurpleButton(&s_SaveNote, "Сохранить", 0, &Button))
		{
			IOHANDLE File = Storage()->OpenFile(s_aFile, IOFLAG_WRITE, IStorage::TYPE_SAVE);
			if(File)
			{
				io_write(File, s_Favorite ? "1" : "0", 1);
				io_write(File, s_Note.GetString(), str_length(s_Note.GetString()));
				io_close(File);
			}
			str_copy(s_aStatus, File ? "Сохранено" : "Ошибка записи", sizeof(s_aStatus));
		}
		NextLine();
		Ui()->DoLabel(&Line, s_aStatus, 14.0f, TEXTALIGN_ML);
		return;
	}

	if(s_Page == 8)
	{
		static char s_aApplied[64] = "";

		NextLine();
		Ui()->DoLabel(&Line, "Расположение HUD", 20.0f, TEXTALIGN_ML);
		// для каждого элемента: показывать, x, y (порядок: скорость, FPS, пинг, время, таймер, сервер, зрители)
		static const char *s_apHud[] = {"Стандарт", "Минимум", "Верхняя строка", "Стример"};
		static const int s_aaaHud[4][CMyHud::NUM_ELEMENTS][3] = {
			{{1, 47, 90}, {1, 2, 3}, {1, 2, 9}, {1, 2, 15}, {1, 68, 92}, {1, 68, 3}, {1, 82, 12}},
			{{1, 47, 90}, {0, 2, 3}, {0, 2, 9}, {0, 2, 15}, {0, 68, 92}, {0, 68, 3}, {0, 82, 12}},
			{{1, 47, 90}, {1, 20, 3}, {1, 30, 3}, {1, 40, 3}, {1, 50, 3}, {1, 60, 3}, {0, 82, 12}},
			{{1, 47, 90}, {1, 2, 3}, {0, 2, 9}, {0, 2, 15}, {1, 45, 3}, {0, 68, 3}, {0, 82, 12}}};
		static CButtonContainer s_aHudButtons[4];
		NextLine();
		for(int i = 0; i < 4; i++)
		{
			Line.VSplitLeft(115.0f, &Button, &Line);
			Line.VSplitLeft(6.0f, nullptr, &Line);
			if(PurpleButton(&s_aHudButtons[i], s_apHud[i], 0, &Button))
			{
				for(int e = 0; e < CMyHud::NUM_ELEMENTS; e++)
				{
					const CMyHud::SElement Item = CMyHud::Element(e);
					*Item.m_pShow = s_aaaHud[i][e][0];
					*Item.m_pX = s_aaaHud[i][e][1];
					*Item.m_pY = s_aaaHud[i][e][2];
				}
				str_format(s_aApplied, sizeof(s_aApplied), "Применено: %s", s_apHud[i]);
			}
		}

		NextLine();
		Ui()->DoLabel(&Line, "Эффекты персонажа", 20.0f, TEXTALIGN_ML);
		// след, свечение, частицы, стиль, длина, свой цвет, оттенок
		static const char *s_apFx[] = {"Неон", "Комета", "Искры", "Выключить"};
		static const int s_aaFx[4][7] = {
			{1, 1, 0, 0, 30, 1, 275},
			{1, 1, 0, 2, 80, 1, 200},
			{1, 0, 1, 1, 50, 1, 40},
			{0, 0, 0, 0, 40, 0, 270}};
		static CButtonContainer s_aFxButtons[4];
		NextLine();
		for(int i = 0; i < 4; i++)
		{
			Line.VSplitLeft(115.0f, &Button, &Line);
			Line.VSplitLeft(6.0f, nullptr, &Line);
			if(PurpleButton(&s_aFxButtons[i], s_apFx[i], 0, &Button))
			{
				g_Config.m_ClFxTrail = s_aaFx[i][0];
				g_Config.m_ClFxGlow = s_aaFx[i][1];
				g_Config.m_ClFxMoveDots = s_aaFx[i][2];
				g_Config.m_ClFxLandDots = s_aaFx[i][2];
				g_Config.m_ClFxTrailStyle = s_aaFx[i][3];
				g_Config.m_ClFxTrailLength = s_aaFx[i][4];
				g_Config.m_ClFxCustomColor = s_aaFx[i][5];
				g_Config.m_ClFxHue = s_aaFx[i][6];
				str_format(s_aApplied, sizeof(s_aApplied), "Применено: %s", s_apFx[i]);
			}
		}

		NextLine();
		Ui()->DoLabel(&Line, s_aApplied, 14.0f, TEXTALIGN_ML);
		return;
	}

	if(s_Page == 7)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Центр уведомлений", 20.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(200.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxNotify, "Всплывающие карточки", Button);
		Line.VSplitLeft(30.0f, nullptr, &Line);
		Line.VSplitLeft(150.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxNotifySound, "Звук", Button);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClFxNotifyTime, &g_Config.m_ClFxNotifyTime, &Line, "Время показа, с", 2, 15);
		NextLine();
		Line.VSplitRight(30.0f, &Line, &Label);
		Ui()->DoScrollbarOption(&g_Config.m_ClFxNotifyHue, &g_Config.m_ClFxNotifyHue, &Line, "Цвет сообщений сервера", 0, 360);
		Label.Draw(CMyNotify::TypeColor(0), IGraphics::CORNER_ALL, 6.0f);

		static CButtonContainer s_TestButton, s_ClearButton;
		NextLine();
		Line.VSplitLeft(150.0f, &Button, &Line);
		if(PurpleButton(&s_TestButton, "Проверить", 0, &Button))
			GameClient()->m_MyNotify.Add("Это тестовое уведомление");
		Line.VSplitLeft(8.0f, nullptr, &Line);
		Line.VSplitLeft(150.0f, &Button, &Line);
		if(PurpleButton(&s_ClearButton, "Очистить историю", 0, &Button))
			GameClient()->m_MyNotify.Clear();

		NextLine();
		Ui()->DoLabel(&Line, GameClient()->m_MyNotify.Num() ? "Последние события:" : "Событий пока нет", 14.0f, TEXTALIGN_ML);
		for(int Age = 0; Age < GameClient()->m_MyNotify.Num() && MainView.h >= 20.0f; Age++)
		{
			const CMyNotify::SEntry &Entry = GameClient()->m_MyNotify.Get(Age);
			MainView.HSplitTop(20.0f, &Line, &MainView);
			char aRow[192];
			str_format(aRow, sizeof(aRow), "%s  %s", Entry.m_aClock, Entry.m_aText);
			TextRender()->TextColor(CMyNotify::TypeColor(Entry.m_Type));
			Ui()->DoLabel(&Line, aRow, 12.0f, TEXTALIGN_ML);
			TextRender()->TextColor(TextRender()->DefaultTextColor());
		}
		return;
	}

	if(s_Page == 4)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Visual Lab", 20.0f, TEXTALIGN_ML);

		CUIRect Preview;
		MainView.HSplitTop(230.0f, &Preview, &MainView);
		MainView.HSplitTop(8.0f, nullptr, &MainView);
		Preview.Draw(ColorRGBA(0.06f, 0.03f, 0.13f, 0.95f), IGraphics::CORNER_ALL, 10.0f);

		static const ColorRGBA s_aThemes[] = {
			ColorRGBA(0.1f, 1.0f, 0.7f), ColorRGBA(0.6f, 0.3f, 1.0f), ColorRGBA(0.1f, 0.6f, 1.0f),
			ColorRGBA(0.05f, 0.05f, 0.05f), ColorRGBA(1.0f, 1.0f, 1.0f)};
		const ColorRGBA Color = g_Config.m_ClFxCustomColor ?
						color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClFxHue / 360.0f, 0.9f, 0.6f)) :
						s_aThemes[g_Config.m_ClFxTheme];

		// тестовый персонаж бегает по восьмёрке
		const float Time = Client()->LocalTime();
		const auto PathAt = [&](float T) {
			return vec2(Preview.x + Preview.w / 2.0f + std::sin(T * 1.8f) * Preview.w * 0.36f,
				Preview.y + Preview.h / 2.0f + std::sin(T * 3.6f) * Preview.h * 0.25f);
		};
		const vec2 Pos = PathAt(Time);
		const float Life = g_Config.m_ClFxTrailLength / 100.0f;

		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		if(g_Config.m_ClFxTrail)
		{
			const int Num = (int)(Life * 60.0f);
			for(int i = Num; i > 0; i--)
			{
				const float Fade = 1.0f - i / (float)Num;
				const vec2 Point = PathAt(Time - i / 60.0f);
				Graphics()->SetColor(Color.r, Color.g, Color.b, 0.4f * Fade);
				if(g_Config.m_ClFxTrailStyle == 0)
					Graphics()->DrawCircle(Point.x, Point.y, 7.0f * Fade, 16);
				else if(g_Config.m_ClFxTrailStyle == 1)
				{
					if(i % 4 == 0)
						Graphics()->DrawCircle(Point.x, Point.y, 4.0f * Fade, 12);
				}
				else
				{
					const vec2 Prev = PathAt(Time - (i + 1) / 60.0f);
					const vec2 Side = normalize(vec2(Prev.y - Point.y, Point.x - Prev.x)) * (3.0f * Fade);
					const IGraphics::CFreeformItem Quad(
						Prev.x + Side.x, Prev.y + Side.y, Prev.x - Side.x, Prev.y - Side.y,
						Point.x + Side.x, Point.y + Side.y, Point.x - Side.x, Point.y - Side.y);
					Graphics()->QuadsDrawFreeform(&Quad, 1);
				}
			}
		}
		if(g_Config.m_ClFxGlow)
		{
			for(int Ring = 0; Ring < 5; Ring++)
			{
				Graphics()->SetColor(Color.r, Color.g, Color.b, 0.07f);
				Graphics()->DrawCircle(Pos.x, Pos.y, 14.0f + Ring * 4.0f, 32);
			}
		}
		if(g_Config.m_ClFxMoveDots)
		{
			for(int i = 0; i < 8; i++)
			{
				const float Age = std::fmod(Time * 2.0f + i / 8.0f, 1.0f);
				const vec2 Point = PathAt(Time - Age * 0.5f) + vec2(0.0f, 10.0f + Age * 18.0f);
				Graphics()->SetColor(Color.r, Color.g, Color.b, 0.8f * (1.0f - Age));
				Graphics()->DrawCircle(Point.x, Point.y, 3.0f * (1.0f - Age) + 1.0f, 8);
			}
		}
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		Graphics()->DrawCircle(Pos.x, Pos.y, 11.0f, 32);
		Graphics()->QuadsEnd();

		NextLine();
		Line.VSplitLeft(200.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxTrail, "След", Button);
		Line.VSplitLeft(30.0f, nullptr, &Line);
		Line.VSplitLeft(200.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxGlow, "Свечение", Button);
		NextLine();
		Line.VSplitLeft(200.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxMoveDots, "Частицы", Button);
		Line.VSplitLeft(30.0f, nullptr, &Line);
		Line.VSplitLeft(200.0f, &Button, &Line);
		Toggle(&g_Config.m_ClFxCustomColor, "Свой цвет", Button);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClFxTrailLength, &g_Config.m_ClFxTrailLength, &Line, "Длина следа", 10, 100);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClFxTrailStyle, &g_Config.m_ClFxTrailStyle, &Line, "Стиль следа", 0, 2);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClFxHue, &g_Config.m_ClFxHue, &Line, "Оттенок своего цвета", 0, 360);
		return;
	}

	if(s_Page == 3)
	{
		NextLine();
		Ui()->DoLabel(&Line, "Оформление чата", 20.0f, TEXTALIGN_ML);
		NextLine();
		Line.VSplitLeft(300.0f, &Button, nullptr);
		Toggle(&g_Config.m_ClFxChat, "Анимации и цветные ники", Button);

		static CButtonContainer s_PurpleButton, s_DefaultButton;
		NextLine();
		Line.VSplitLeft(180.0f, &Button, &Line);
		if(PurpleButton(&s_PurpleButton, "Фиолетовый фон", 0, &Button))
			g_Config.m_ClChatBackgroundColor = ColorHSLA(0.74f, 0.6f, 0.12f, 0.75f).Pack(true);
		Line.VSplitLeft(6.0f, nullptr, &Line);
		Line.VSplitLeft(180.0f, &Button, &Line);
		if(PurpleButton(&s_DefaultButton, "Стандартный фон", 0, &Button))
			g_Config.m_ClChatBackgroundColor = 201326592;
		return;
	}

	if(s_Page == 2)
	{
		static CButtonContainer s_aMenuThemes[5];
		static const char *s_apNames[] = {"Dark Neon", "Purple", "Cyber Blue", "Black", "White"};
		const ColorHSLA aColors[5] = {
			ColorHSLA(0.45f, 0.8f, 0.2f, 0.7f),
			ColorHSLA(0.74f, 0.6f, 0.22f, 0.7f),
			ColorHSLA(0.58f, 0.8f, 0.28f, 0.7f),
			ColorHSLA(0.0f, 0.0f, 0.05f, 0.85f),
			ColorHSLA(0.0f, 0.0f, 0.65f, 0.6f)};
		NextLine();
		Ui()->DoLabel(&Line, "Тема меню", 14.0f, TEXTALIGN_ML);
		NextLine();
		const float ThemeWidth = Line.w / 5.0f;
		for(int i = 0; i < 5; i++)
		{
			Line.VSplitLeft(ThemeWidth, &Button, &Line);
			Button.VMargin(3.0f, &Button);
			const unsigned Packed = aColors[i].Pack(true);
			if(PurpleButton(&s_aMenuThemes[i], s_apNames[i], g_Config.m_UiColor == Packed, &Button))
				g_Config.m_UiColor = Packed;
		}

		NextLine();
		for(int i = 0; i < CMyHud::NUM_ELEMENTS; i++)
		{
			const CMyHud::SElement Item = CMyHud::Element(i);
			if(i == 4)
				NextLine();
			if(i % 2 == 0 && i != 0 && i != 4)
				NextLine();
			Line.VSplitLeft(150.0f, &Button, &Line);
			Line.VSplitLeft(30.0f, nullptr, &Line);
			Toggle(Item.m_pShow, Item.m_pName, Button);
		}
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClMyHudSize, &g_Config.m_ClMyHudSize, &Line, "Размер", 8, 30);
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClMyHudAlpha, &g_Config.m_ClMyHudAlpha, &Line, "Прозрачность", 20, 100);
		NextLine();
		Ui()->DoLabel(&Line, "Перетащите элементы мышью на макете экрана:", 14.0f, TEXTALIGN_ML);

		CUIRect Preview;
		MainView.HSplitTop(200.0f, &Preview, &MainView);
		Preview.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.4f), IGraphics::CORNER_ALL, 8.0f);

		static int s_Dragged = -1;
		if(!Ui()->MouseButton(0))
			s_Dragged = -1;
		for(int i = 0; i < CMyHud::NUM_ELEMENTS; i++)
		{
			const CMyHud::SElement Item = CMyHud::Element(i);
			if(!*Item.m_pShow)
				continue;
			CUIRect Box = {Preview.x + Preview.w * *Item.m_pX / 100.0f, Preview.y + Preview.h * *Item.m_pY / 100.0f, 64.0f, 16.0f};
			if(s_Dragged < 0 && Ui()->MouseButton(0) && Ui()->MouseInside(&Box))
				s_Dragged = i;
			if(s_Dragged == i)
			{
				*Item.m_pX = std::clamp((int)((Ui()->MouseX() - 32.0f - Preview.x) / Preview.w * 100.0f), 0, 88);
				*Item.m_pY = std::clamp((int)((Ui()->MouseY() - 8.0f - Preview.y) / Preview.h * 100.0f), 0, 92);
			}
			Box.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, s_Dragged == i ? 0.5f : 0.25f), IGraphics::CORNER_ALL, 4.0f);
			Ui()->DoLabel(&Box, Item.m_pName, 10.0f, TEXTALIGN_MC);
		}
		return;
	}

	if(s_Page == 1)
	{
		NextLine();
		Ui()->DoScrollbarOption(&g_Config.m_ClWheelSectors, &g_Config.m_ClWheelSectors, &Line, "Количество секторов", 4, 8);

		static CLineInput s_aInputs[8];
		for(int i = 0; i < g_Config.m_ClWheelSectors; i++)
		{
			NextLine();
			char aLabel[32];
			str_format(aLabel, sizeof(aLabel), "Сектор %d", i + 1);
			Line.VSplitLeft(100.0f, &Label, &Line);
			Ui()->DoLabel(&Label, aLabel, 14.0f, TEXTALIGN_ML);
			s_aInputs[i].SetBuffer(CChatWheel::Message(i), 128);
			Ui()->DoEditBox(&s_aInputs[i], &Line, 14.0f);
		}

		NextLine();
		Ui()->DoLabel(&Line, "Назначить клавишу колеса (заменит её прежний бинд):", 14.0f, TEXTALIGN_ML);
		static const char *s_apKeys[] = {"V", "B", "X"};
		static const int s_aKeys[] = {KEY_V, KEY_B, KEY_X};
		static CButtonContainer s_aKeyButtons[3];
		NextLine();
		for(int i = 0; i < 3; i++)
		{
			Line.VSplitLeft(80.0f, &Button, &Line);
			Line.VSplitLeft(6.0f, nullptr, &Line);
			if(PurpleButton(&s_aKeyButtons[i], s_apKeys[i], 0, &Button))
				GameClient()->m_Binds.Bind(s_aKeys[i], "+chatwheel");
		}
		return;
	}

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxTrail, "След за персонажем", Button);

	NextLine();
	Ui()->DoScrollbarOption(&g_Config.m_ClFxTrailLength, &g_Config.m_ClFxTrailLength, &Line, "Длина следа", 10, 100);

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxGlow, "Свечение персонажа", Button);

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxOthers, "Эффекты у других игроков", Button);

	NextLine();
	Ui()->DoLabel(&Line, "Цветовая тема", 14.0f, TEXTALIGN_ML);

	static const char *s_apThemes[] = {"Dark Neon", "Midnight Purple", "Cyber Blue", "Minimal Black", "Clean White"};
	static CButtonContainer s_aThemeButtons[5];
	NextLine();
	const float Width = Line.w / 5.0f;
	for(int i = 0; i < 5; i++)
	{
		Line.VSplitLeft(Width, &Button, &Line);
		Button.VMargin(3.0f, &Button);
		if(PurpleButton(&s_aThemeButtons[i], s_apThemes[i], g_Config.m_ClFxTheme == i, &Button))
			g_Config.m_ClFxTheme = i;
	}

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxMoveDots, "Частицы при беге", Button);
	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxLandDots, "Частицы при приземлении", Button);

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxIndicators, "Расстояние до игроков", Button);

	static CButtonContainer s_aStyles[3];
	static const char *s_apStyles[] = {"Плавный", "Точки", "Линия"};
	NextLine();
	Line.VSplitLeft(100.0f, &Label, &Line);
	Ui()->DoLabel(&Label, "Стиль следа", 13.0f, TEXTALIGN_ML);
	for(int i = 0; i < 3; i++)
	{
		Line.VSplitLeft(90.0f, &Button, &Line);
		Line.VSplitLeft(6.0f, nullptr, &Line);
		if(PurpleButton(&s_aStyles[i], s_apStyles[i], g_Config.m_ClFxTrailStyle == i, &Button))
			g_Config.m_ClFxTrailStyle = i;
	}

	NextLine();
	Line.VSplitLeft(300.0f, &Button, nullptr);
	Toggle(&g_Config.m_ClFxCustomColor, "Свой цвет эффектов", Button);
	if(g_Config.m_ClFxCustomColor)
	{
		NextLine();
		Line.VSplitRight(30.0f, &Line, &Label);
		Ui()->DoScrollbarOption(&g_Config.m_ClFxHue, &g_Config.m_ClFxHue, &Line, "Оттенок", 0, 360);
		Label.Draw(color_cast<ColorRGBA>(ColorHSLA(g_Config.m_ClFxHue / 360.0f, 0.9f, 0.6f)), IGraphics::CORNER_ALL, 6.0f);
	}

	static CButtonContainer s_ResetButton;
	NextLine();
	Line.VSplitLeft(180.0f, &Button, nullptr);
	if(PurpleButton(&s_ResetButton, "Сбросить эффекты", 0, &Button))
	{
		g_Config.m_ClFxTrail = 1;
		g_Config.m_ClFxTrailLength = 40;
		g_Config.m_ClFxGlow = 1;
		g_Config.m_ClFxOthers = 0;
		g_Config.m_ClFxTheme = 0;
		g_Config.m_ClFxMoveDots = 1;
		g_Config.m_ClFxLandDots = 1;
		g_Config.m_ClFxTrailStyle = 0;
		g_Config.m_ClFxCustomColor = 0;
		g_Config.m_ClFxHue = 270;
	}
}

bool CMenus::RenderHslaScrollbars(CUIRect *pRect, unsigned int *pColor, bool Alpha, float DarkestLight)
{
	const unsigned PrevPackedColor = *pColor;
	ColorHSLA Color(*pColor, Alpha);
	const ColorHSLA OriginalColor = Color;
	const char *apLabels[] = {Localize("Hue"), Localize("Sat."), Localize("Lht."), Localize("Alpha")};
	const float SizePerEntry = 20.0f;
	const float MarginPerEntry = 5.0f;
	const float PreviewMargin = 2.5f;
	const float PreviewHeight = 40.0f + 2 * PreviewMargin;
	const float OffY = (SizePerEntry + MarginPerEntry) * (3 + (Alpha ? 1 : 0)) - PreviewHeight;

	CUIRect Preview;
	pRect->VSplitLeft(PreviewHeight, &Preview, pRect);
	Preview.HSplitTop(OffY / 2.0f, nullptr, &Preview);
	Preview.HSplitTop(PreviewHeight, &Preview, nullptr);

	Preview.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);
	Preview.Margin(PreviewMargin, &Preview);
	Preview.Draw(color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight)), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);

	auto &&RenderHueRect = [&](CUIRect *pColorRect) {
		float CurXOff = pColorRect->x;
		const float SizeColor = pColorRect->w / 6;

		// red to yellow
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 0, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		// yellow to green
		CurXOff += SizeColor;
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// green to turquoise
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// turquoise to blue
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 1, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// blue to purple
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// purple to red
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}
	};

	auto &&RenderSaturationRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.s = 0.0f;
		RightColor.s = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderLightingRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.l = DarkestLight;
		RightColor.l = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderAlphaRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColorFull) {
		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(0.0f));
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(1.0f));

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	for(int i = 0; i < 3 + Alpha; i++)
	{
		CUIRect Button, Label;
		pRect->HSplitTop(SizePerEntry, &Button, pRect);
		pRect->HSplitTop(MarginPerEntry, nullptr, pRect);
		Button.VSplitLeft(140.0f, &Label, &Button);
		Label.VMargin(10.0f, &Label);

		Button.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 1.0f);

		CUIRect Rail;
		Button.Margin(2.0f, &Rail);

		char aBuf[32];

		// Hue
		if(i == 0)
			str_format(aBuf, sizeof(aBuf), "%s: %.1f° (%03d)", apLabels[i], Color[i] * 360.0f, round_to_int(Color[i] * 255.0f));
		// Lht
		else if(i == 2)
		{
			// handle internal light clamping, see `UnclampLighting`
			float Lht = DarkestLight + Color[i] * (1.0f - DarkestLight);
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Lht * 100.0f, round_to_int(Color[i] * 255.0f));
		}
		// Sat and Alpha
		else
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Color[i] * 100.0f, round_to_int(Color[i] * 255.0f));
		Ui()->DoLabel(&Label, aBuf, 12.0f, TEXTALIGN_ML);

		ColorRGBA HandleColor;
		Graphics()->TextureClear();
		Graphics()->TrianglesBegin();
		if(i == 0)
		{
			RenderHueRect(&Rail);
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f));
		}
		else if(i == 1)
		{
			RenderSaturationRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f));
		}
		else if(i == 2)
		{
			RenderLightingRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight));
		}
		else if(i == 3)
		{
			RenderAlphaRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight)));
			HandleColor = color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight));
		}
		Graphics()->TrianglesEnd();

		Color[i] = Ui()->DoScrollbarH(&((char *)pColor)[i], &Button, Color[i], &HandleColor);
	}

	if(OriginalColor != Color)
	{
		*pColor = Color.Pack(Alpha);
	}
	return PrevPackedColor != *pColor;
}
