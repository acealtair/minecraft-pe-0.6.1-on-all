#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__EditWorldScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__EditWorldScreen_H__

#include "../Screen.h"
#include "../components/Button.h"
#include "../components/TextBox.h"
#include "../components/ColumnScroll.h"
#include "../../../world/level/storage/LevelStorageSource.h"
#include "../../../world/level/storage/LevelData.h"

// Rename, game mode, world rules, clone and delete. The seed and world
// options are fixed once a world exists.
class EditWorldScreen: public Screen
{
public:
	EditWorldScreen(const LevelSummary& level);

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
	void updateLabels();
	void layoutColumn();
	bool narrow() const { return width < ColumnScroll::MinTwoColumnWidth; }
	ColumnScroll column;
	void save();
	void leave();

	LevelSummary _level;
	LevelData _data;
	bool _loaded;
	bool _showRules;
	bool _changed;

	Touch::THeader bHeader;
	Touch::TButton bBack, bGamemode, bRules, bClone, bDelete;
	Touch::TButton bModern, bKeep, bCheats, bWeather, bDone;
	TextBox tName;
};

#endif
