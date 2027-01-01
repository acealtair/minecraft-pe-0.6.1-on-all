#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__

#include "ChooseLevelScreen.h"
#include "WaterSlider.h"
#include "OreSlider.h"
#include "../../../world/level/LevelSettings.h"
#include "../components/TextBox.h"
#include "../components/ColumnScroll.h"
#include "../components/Button.h"    // for Touch::THeader
class Button;
class ImageButton;

class SimpleChooseLevelScreen: public ChooseLevelScreen
{
public:
	SimpleChooseLevelScreen(const std::string& levelName);

	virtual ~SimpleChooseLevelScreen();

	void init();
	void setupPositions();
	void tick();

	void render(int xm, int ym, float a);

	void buttonClicked(Button* button);
	bool handleBackEvent(bool isDown);
	virtual void keyPressed(int eventKey);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseWheel(int dx, int dy, int xm, int ym);
	virtual void mouseReleased(int x, int y, int buttonNum);

private:
	void updateOptionLabels();
	void layoutColumn();
	bool narrow() const { return width < ColumnScroll::MinTwoColumnWidth; }
	ColumnScroll column;

	// "World options" page toggles plus "Done"
	static const int OPTION_BUTTONS = 12;
	Button* bOptions;
	Button* bMore;
	bool showMore;
	Button* bWorld[OPTION_BUTTONS];
	bool showOptions;
	bool showRules;
	Button* bCrouchRule;
	Button* bKeepRule;
	Button* bWeatherRule;
	Button* bRulesDone;
	WaterSlider waterSlider;
	OreSlider oreSlider;
private:
	WorldOptions world;

	Touch::THeader* bHeader;
	Button* bGamemode;
	Button* bRules;
	ImageButton* bBack;
	Button* bCreate;
	bool hasChosen;

	std::string levelName;
	int gamemode;
	bool cheatsEnabled;

	TextBox tLevelName;
	TextBox tSeed;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__*/
