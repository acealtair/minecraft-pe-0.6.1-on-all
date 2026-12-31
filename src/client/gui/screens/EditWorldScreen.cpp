#include "EditWorldScreen.h"
#include "ScreenChooser.h"
#include "touch/TouchSelectWorldScreen.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/StringUtils.h"
#include <cstdio>

EditWorldScreen::EditWorldScreen( const LevelSummary& level )
:	_level(level),
	_loaded(false),
	_showRules(false),
	_changed(false),
	bHeader(0, "Edit world"),
	bBack(1, "Back"),
	bGamemode(2, ""),
	bRules(3, "World rules"),
	bClone(4, "Clone world"),
	bDelete(5, "Delete world"),
	bModern(6, ""), bKeep(7, ""), bCheats(8, ""), bWeather(9, ""),
	bDone(10, "Done"),
	tName(0, "World name")
{
}

void EditWorldScreen::init()
{
	_loaded = minecraft->getLevelSource()->readLevel(_level.id, _data);
	tName.text = _level.name;
	textBoxes.push_back(&tName);

	Button* all[] = { &bHeader, &bBack, &bGamemode, &bRules, &bClone, &bDelete,
		&bModern, &bKeep, &bCheats, &bWeather, &bDone };
	for (int i = 0; i < 11; ++i) {
		buttons.push_back(all[i]);
		if (all[i] != &bHeader) tabButtons.push_back(all[i]);
	}
	updateLabels();
}

void EditWorldScreen::updateLabels()
{
	const WorldOptions& o = _data.worldOptions;
	bGamemode.msg = _data.getGameType() == GameType::Creative? "Creative mode" : "Survival mode";
	bModern.msg = o.crouchSprint? "Modern movement: On" : "Modern movement: Off";
	bKeep.msg = o.keepInventory? "Keep inventory: On" : "Keep inventory: Off";
	bCheats.msg = _data.getAllowCheats()? "Cheats: On" : "Cheats: Off";
	bWeather.msg = o.weatherCycle? "Weather cycle: On" : "Weather cycle: Off";
}

void EditWorldScreen::setupPositions()
{
	const int away = -10000;
	const int centerX = width / 2;

	bBack.x = 0;
	bBack.y = bHeader.y = 0;
	bBack.width = 40;
	bHeader.x = bBack.width;
	bHeader.width = width - bBack.width;
	bHeader.height = bBack.height;
	const int top = bBack.height;

	tName.width = 200;
	tName.x = _showRules? away : centerX - 100;
	tName.y = top + 14;

	Button* main[] = { &bGamemode, &bRules, &bClone, &bDelete };
	for (int i = 0; i < 4; ++i) {
		main[i]->width = 98;
		main[i]->height = 24;
		main[i]->x = _showRules? away : centerX - 100 + (i % 2) * 102;
		main[i]->y = top + 56 + (i / 2) * 28;
	}

	Button* rules[] = { &bModern, &bKeep, &bCheats, &bWeather };
	for (int i = 0; i < 4; ++i) {
		rules[i]->width = 164;
		rules[i]->height = 18;
		rules[i]->x = !_showRules? away : (i % 2 == 0)? centerX - 166 : centerX + 2;
		rules[i]->y = top + 2 + (i / 2) * 19;
	}
	bDone.width = 120;
	bDone.x = _showRules? centerX - 60 : away;
	bDone.y = top + 4 + 6 * 19;
	if (narrow()) layoutColumn();
}

void EditWorldScreen::layoutColumn()
{
	const int w = width - 8 < 200 ? width - 8 : 200;
	column.begin(bBack.height + 2, height - 2);
	if (_showRules) {
		Button* rules[] = { &bModern, &bKeep, &bCheats, &bWeather, &bDone };
		for (int i = 0; i < 5; ++i) column.add(*rules[i], width, w);
	} else {
		// label above, seed below
		column.add(tName, width, w, 12);
		column.next += 14;
		Button* main[] = { &bGamemode, &bRules, &bClone, &bDelete };
		for (int i = 0; i < 4; ++i) column.add(*main[i], width, w);
	}
	if (column.end()) layoutColumn();
}

void EditWorldScreen::mouseWheel(int dx, int dy, int xm, int ym)
{
	if (narrow() && column.wheel(dy)) setupPositions();
}

void EditWorldScreen::mouseReleased(int x, int y, int buttonNum)
{
	if (narrow() && column.dragged && clickedButton) {
		clickedButton->released(x, y);
		clickedButton = NULL;
	}
	Screen::mouseReleased(x, y, buttonNum);
}

void EditWorldScreen::tick()
{
	tName.tick(minecraft);
}

void EditWorldScreen::render( int xm, int ym, float a )
{
	if (narrow() && column.drag(ym)) setupPositions();
	renderDirtBackground(0);
	if (!_showRules && tName.x >= 0) {
		drawString(minecraft->font, "World name:", tName.x, tName.y - Font::DefaultLineHeight - 2, 0xffcccccc);
		char seed[48];
		sprintf(seed, "Seed: %ld", _data.getSeed());
		drawCenteredString(minecraft->font, seed, width / 2, tName.y + tName.height + 6, 0xffaaaaaa);
	}
	Screen::render(xm, ym, a);
}

void EditWorldScreen::save()
{
	if (!_loaded) return;
	LevelStorageSource* source = minecraft->getLevelSource();
	if (_changed) source->writeLevel(_level.id, _data);
	_changed = false;

	const std::string name = Util::stringTrim(tName.text);
	if (!name.empty() && name != _level.name)
		source->renameLevel(_level.id, name);
}

void EditWorldScreen::leave()
{
	save();
	minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
}

void EditWorldScreen::buttonClicked( Button* button )
{
	WorldOptions& o = _data.worldOptions;
	if (button == &bBack) {
		leave();
	} else if (button == &bRules || button == &bDone) {
		_showRules = (button == &bRules);
		column.offset = 0;
		tName.loseFocus(minecraft);
		setupPositions();
	} else if (button == &bClone) {
		save();
		minecraft->getLevelSource()->cloneLevel(_level.id, tName.text + " copy");
		minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
	} else if (button == &bDelete) {
		minecraft->setScreen(new Touch::TouchDeleteWorldScreen(_level));
	} else {
		if (button == &bGamemode) _data.setGameType(_data.getGameType() == GameType::Creative? GameType::Survival : GameType::Creative);
		else if (button == &bModern) o.crouchSprint = !o.crouchSprint;
		else if (button == &bKeep) o.keepInventory = !o.keepInventory;
		else if (button == &bCheats) _data.setAllowCheats(!_data.getAllowCheats());
		else if (button == &bWeather) o.weatherCycle = !o.weatherCycle;
		else return;
		_changed = true;
		updateLabels();
	}
}

bool EditWorldScreen::handleBackEvent( bool isDown )
{
	if (!isDown) leave();
	return true;
}

void EditWorldScreen::keyPressed( int eventKey )
{
	if (eventKey == Keyboard::KEY_ESCAPE) {
		leave();
		return;
	}
	Screen::keyPressed(eventKey);
}

void EditWorldScreen::mouseClicked( int x, int y, int buttonNum )
{
	if (narrow()) column.press(y);
	if (buttonNum == MouseAction::ACTION_LEFT) {
		if (x >= tName.x && x < tName.x + tName.width && y >= tName.y - 12 && y < tName.y + tName.height)
			tName.setFocus(minecraft);
		else
			tName.loseFocus(minecraft);
	}
	Screen::mouseClicked(x, y, buttonNum);
}
