#include "SimpleChooseLevelScreen.h"
#include "ProgressScreen.h"
#include "ScreenChooser.h"
#include "../components/Button.h"
#include "../components/ImageButton.h"
#include "../../Minecraft.h"
#include "../../../world/level/LevelSettings.h"
#include "../../../platform/time.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/log.h"
#include <locale/I18n.h>

SimpleChooseLevelScreen::SimpleChooseLevelScreen(const std::string& levelName)
:   bOptions(nullptr),
    bWorld(),
    showOptions(false),
    showRules(false),
    bCrouchRule(nullptr),
    bKeepRule(nullptr),
    bWeatherRule(nullptr),
    bRulesDone(nullptr),
    bHeader(nullptr),
    bGamemode(nullptr),
    bRules(nullptr),
    bBack(nullptr),
    bCreate(nullptr),
    levelName(levelName),
    hasChosen(false),
    gamemode(GameType::Survival),
    cheatsEnabled(false),
    tLevelName(0, "World name"),
    tSeed(1, "World seed")
{
}

SimpleChooseLevelScreen::~SimpleChooseLevelScreen()
{
    if (bHeader) delete bHeader;
    delete bGamemode;
    delete bRules;
    delete bCrouchRule;
    delete bKeepRule;
    delete bWeatherRule;
    delete bRulesDone;
    delete bBack;
    delete bCreate;
    delete bOptions;
    for (auto* b : bWorld) delete b;
}

void SimpleChooseLevelScreen::init()
{
    // make sure the base class loads the existing level list; the
    // derived screen uses ChooseLevelScreen::getUniqueLevelName(), which
    // depends on `levels` being populated.  omitting this used to result
    // in duplicate IDs ("creating the second world would load the
    // first") when the name already existed.
    ChooseLevelScreen::init();

    tLevelName.text = I18n::get("selectWorld.newWorld");

    // header + close button
    bHeader = new Touch::THeader(0, I18n::get("selectWorld.create"));
    // create the back/X button as ImageButton like CreditsScreen
    bBack = new ImageButton(2, "");
    {
        ImageDef def;
        def.name = "gui/touchgui.png";
        def.width = 34;
        def.height = 26;
        def.setSrc(IntRectangle(150, 0, (int)def.width, (int)def.height));
        bBack->setImageDef(def, true);
    }
    if (minecraft->options.getIntValue(OPTIONS_MENU_STYLE) != 2) {
        bGamemode = new Touch::TButton(1, I18n::get("selectWorld.gameMode.survival"));
        bRules   = new Touch::TButton(4, "World rules");
        bCreate  = new Touch::TButton(3, I18n::get("selectWorld.create"));
    } else {
        bGamemode = new Button(1, I18n::get("selectWorld.gameMode.survival"));
        bRules   = new Button(4, "World rules");
        bCreate  = new Button(3, I18n::get("Create"));
    }

    buttons.push_back(bHeader);
    buttons.push_back(bBack);
    buttons.push_back(bGamemode);
    buttons.push_back(bRules);
    buttons.push_back(bCreate);

    tabButtons.push_back(bGamemode);
    tabButtons.push_back(bRules);
    tabButtons.push_back(bBack);
    tabButtons.push_back(bCreate);

    const bool touch = minecraft->options.getIntValue(OPTIONS_MENU_STYLE) != 2;
    bOptions = touch ? (Button*) new Touch::TButton(5, "World options") : new Button(5, "World options");
    buttons.push_back(bOptions);
    tabButtons.push_back(bOptions);
    for (int i = 0; i < OPTION_BUTTONS; i++) {
        bWorld[i] = touch ? (Button*) new Touch::TButton(10 + i, "") : new Button(10 + i, "");
        buttons.push_back(bWorld[i]);
        tabButtons.push_back(bWorld[i]);
    }
    bCrouchRule = touch ? (Button*) new Touch::TButton(30, "") : new Button(30, "");
    bRulesDone = touch ? (Button*) new Touch::TButton(31, "Done") : new Button(31, "Done");
    bKeepRule = touch ? (Button*) new Touch::TButton(31, "") : new Button(31, "");
    bWeatherRule = touch ? (Button*) new Touch::TButton(31, "") : new Button(31, "");
    for (Button* b : { bCrouchRule, bKeepRule, bWeatherRule, bRulesDone }) {
        buttons.push_back(b);
        tabButtons.push_back(b);
    }
    // only used on narrow screens, to keep the first page short
    showMore = false;
    bMore = touch ? (Button*) new Touch::TButton(6, "More...") : new Button(6, "More...");
    buttons.push_back(bMore);
    tabButtons.push_back(bMore);
    updateOptionLabels();

    textBoxes.push_back(&tLevelName);
    textBoxes.push_back(&tSeed);
}

void SimpleChooseLevelScreen::updateOptionLabels()
{
    static const char* biomes[] = { "All", "Forest", "Plains", "Desert", "Taiga", "Tundra", "Rainforest" };
    bWorld[0]->msg = world.flat ? "Type: Flat" : "Type: Normal";
    bWorld[1]->msg = std::string("Biome: ") + biomes[world.biome];
    bWorld[2]->msg = world.noCaves ? "Caves: Off" : "Caves: On";
    bWorld[3]->msg = world.noRavines ? "Ravines: Off" : "Ravines: On";
    bWorld[4]->msg = world.noLakes ? "Lakes: Off" : "Lakes: On";
    bWorld[8]->msg = world.noTrees ? "Trees: Off" : "Trees: On";
    bWorld[5]->msg = world.noVegetation ? "Vegetation: Off" : "Vegetation: On";
    bWorld[6]->msg = world.bigTrees ? "Big Tree (I hate myself): On" : "Big Tree (I hate myself): Off";
    bWorld[7]->msg = "Done";
    bWorld[9]->msg = world.noPassive ? "Passive mobs: Off" : "Passive mobs: On";
    bWorld[10]->msg = world.noHostile ? "Hostile mobs: Off" : "Hostile mobs: On";
    bWorld[11]->msg = cheatsEnabled ? "Cheats: On" : "Cheats: Off";
    bCrouchRule->msg = world.crouchSprint ? "Modern movement: On" : "Modern movement: Off";
    bWeatherRule->msg = world.weatherCycle ? "Weather cycle: On" : "Weather cycle: Off";
    bKeepRule->msg = world.keepInventory ? "Keep inventory: On" : "Keep inventory: Off";
}

void SimpleChooseLevelScreen::setupPositions()
{
    int buttonHeight = bBack->height;

    // position back button in upper-right
    bBack->x = width - bBack->width;
    bBack->y = 0;

    // header occupies remaining top bar
    if (bHeader) {
        bHeader->x = 0;
        bHeader->y = 0;
        bHeader->width = width - bBack->width;
        bHeader->height = buttonHeight;
    }

    // layout the form elements below the header
    int centerX = width / 2;
    const int padding = 5;

    tLevelName.width = tSeed.width = 200;
    tLevelName.x = centerX - tLevelName.width / 2;
    tLevelName.y = buttonHeight + 20;

    tSeed.x = tLevelName.x;
    tSeed.y = tLevelName.y + 30;

    const int buttonWidth = 90;
    const int buttonSpacing = 6;
    const int totalButtonWidth = buttonWidth * 3 + buttonSpacing * 2;

    bGamemode->width = buttonWidth;
    bRules->width = buttonWidth;
    bOptions->width = buttonWidth;

    bGamemode->x = centerX - totalButtonWidth / 2;
    bRules->x = bGamemode->x + buttonWidth + buttonSpacing;

    // compute vertical centre for buttons in remaining space
    {
        int bottomPad = 20;
        int availTop = buttonHeight + 20 + 30 + 10; // just below seed
        int availBottom = height - bottomPad - bCreate->height - 10; // leave some gap before create
        int availHeight = availBottom - availTop;
        if (availHeight < 0) availHeight = 0;
        int y = availTop + (availHeight - bGamemode->height) / 2;
        bGamemode->y = y;
        bRules->y = y;
        bOptions->y = y;
    }
    bOptions->x = bRules->x + buttonWidth + buttonSpacing;

    bCreate->width = 100;
    bCreate->x = centerX - bCreate->width / 2;
    int bottomPadding = 20;
    bCreate->y = height - bottomPadding - bCreate->height;

    // two columns: the toggles, then the water slider row and "Done"
    static const int order[] = { 0, 1, 2, 3, 4, 8, 5, 6, 9, 10 };
    const int rowHeight = 19;
    for (int k = 0; k < 10; k++) {
        Button* b = bWorld[order[k]];
        b->width = 164;
        b->height = rowHeight - 1;
        b->x = (k % 2 == 0) ? centerX - 166 : centerX + 2;
        b->y = buttonHeight + 2 + (k / 2) * rowHeight;
    }
    // the slider fills the free cell next to the last toggle
    waterSlider.x = showOptions ? centerX - 166 : -10000;
    waterSlider.y = buttonHeight + 2 + 5 * rowHeight;
    waterSlider.width = 164;
    waterSlider.height = 18;
    oreSlider.x = showOptions ? centerX + 2 : -10000;
    oreSlider.y = waterSlider.y;
    oreSlider.width = 164;
    oreSlider.height = 18;
    bWorld[7]->width = 120;
    bWorld[7]->x = centerX - 60;
    bWorld[7]->y = buttonHeight + 4 + 6 * rowHeight;

    // world rules use the same grid as world options
    Button* rules[] = { bCrouchRule, bKeepRule, bWorld[11], bWeatherRule };
    for (int k = 0; k < 4; k++) {
        rules[k]->width = 164;
        rules[k]->height = rowHeight - 1;
        rules[k]->x = (k % 2 == 0) ? centerX - 166 : centerX + 2;
        rules[k]->y = buttonHeight + 2 + (k / 2) * rowHeight;
    }
    bRulesDone->width = 120;
    bRulesDone->x = centerX - 60;
    bRulesDone->y = buttonHeight + 4 + 6 * rowHeight;

    // only one page is shown: move the others off screen
    const int away = -10000;
    if (showOptions || showRules) {
        bGamemode->x = bRules->x = bOptions->x = bCreate->x = away;
        tLevelName.x = tSeed.x = away;
    }
    if (!showOptions) {
        for (auto* b : bWorld) b->x = away;
    } else {
        // Cheats lives on the rules page; it would cover the Caves toggle here
        bWorld[11]->x = away;
    }
    if (!showRules) {
        bCrouchRule->x = bKeepRule->x = bWeatherRule->x = bRulesDone->x = away;
    } else {
        bWorld[11]->x = centerX - 166;
    }
    bMore->x = ColumnScroll::Away;
    if (narrow()) layoutColumn();
}

void SimpleChooseLevelScreen::layoutColumn()
{
    const int w = width - 8 < 200 ? width - 8 : 200;
    const int top = bBack->height + 2;
    column.begin(top, height - 2);
    if (showOptions) {
        static const int order[] = { 0, 1, 2, 3, 4, 8, 5, 6, 9, 10 };
        for (int k = 0; k < 10; k++) column.add(*bWorld[order[k]], width, w);
        column.add(waterSlider, width, w);
        column.add(oreSlider, width, w);
        column.add(*bWorld[7], width, w);
    } else if (showRules) {
        Button* rules[] = { bCrouchRule, bKeepRule, bWorld[11], bWeatherRule, bRulesDone };
        for (Button* b : rules) column.add(*b, width, w);
    } else {
        bMore->msg = showMore ? "Done" : "More...";
        if (showMore) {
            bGamemode->x = bCreate->x = ColumnScroll::Away;
            column.add(tLevelName, width, w, 12);
            column.add(tSeed, width, w, 12);
            Button* more[] = { bRules, bOptions, bMore };
            for (Button* b : more) column.add(*b, width, w);
        } else {
            tLevelName.x = tSeed.x = ColumnScroll::Away;
            bRules->x = bOptions->x = ColumnScroll::Away;
            Button* main[] = { bGamemode, bMore, bCreate };
            for (Button* b : main) column.add(*b, width, w);
        }
    }
    if (column.end()) layoutColumn();
}

void SimpleChooseLevelScreen::mouseWheel(int dx, int dy, int xm, int ym)
{
    if (narrow() && column.wheel(dy)) setupPositions();
}

void SimpleChooseLevelScreen::tick()
{
    waterSlider.tick(minecraft);
    oreSlider.tick(minecraft);
    // let any textboxes handle their own blinking/input
    for (auto* tb : textBoxes)
        tb->tick(minecraft);
}

void SimpleChooseLevelScreen::render( int xm, int ym, float a )
{
    if (narrow()) {
        const bool moved = column.drag(ym);
        if (column.dragged) {
            waterSlider.cancel();
            oreSlider.cancel();
        }
        if (moved) setupPositions();
    }
    renderDirtBackground(0);
    glEnable2(GL_BLEND);

    const char* modeDesc = NULL;
    if (gamemode == GameType::Survival) {
        modeDesc = "Mobs, health and gather resources";
    } else if (gamemode == GameType::Creative) {
        modeDesc = "Unlimited resources and flying";
    }
    if (showOptions) waterSlider.render(minecraft, xm, ym);
    if (showOptions) oreSlider.render(minecraft, xm, ym);
    if (modeDesc && !showOptions && !showRules && !narrow()) {
        drawCenteredString(minecraft->font, modeDesc, width / 2, bGamemode->y + bGamemode->height + 4, 0xffcccccc);
    }

    if (!showOptions && !showRules && tLevelName.x >= 0) drawString(minecraft->font, "World name:", tLevelName.x, tLevelName.y - Font::DefaultLineHeight - 2, 0xffcccccc);
    if (!showOptions && !showRules && tSeed.x >= 0) drawString(minecraft->font, "World seed:", tSeed.x, tSeed.y - Font::DefaultLineHeight - 2, 0xffcccccc);

    if (showRules && !narrow()) {
        drawCenteredString(minecraft->font, "Modern movement: sprint, crouch, jump on the right", width / 2, bWorld[11]->y + bWorld[11]->height + 8, 0xffcccccc);
    }
    Screen::render(xm, ym, a);
    glDisable2(GL_BLEND);
}

// mouse clicks should also manage textbox focus explicitly
void SimpleChooseLevelScreen::mouseClicked(int x, int y, int buttonNum)
{
    if (narrow()) column.press(y);
    if (showOptions) waterSlider.mouseClicked(minecraft, x, y, buttonNum);
    if (showOptions) oreSlider.mouseClicked(minecraft, x, y, buttonNum);

    if (buttonNum == MouseAction::ACTION_LEFT) {
        // determine if the click landed on either textbox or its label above
        int lvlTop = tLevelName.y - (Font::DefaultLineHeight + 4);
        int lvlBottom = tLevelName.y + tLevelName.height;
        int lvlLeft = tLevelName.x;
        int lvlRight = tLevelName.x + tLevelName.width;
        bool clickedLevel = x >= lvlLeft && x < lvlRight && y >= lvlTop && y < lvlBottom;

        int seedTop = tSeed.y - (Font::DefaultLineHeight + 4);
        int seedBottom = tSeed.y + tSeed.height;
        int seedLeft = tSeed.x;
        int seedRight = tSeed.x + tSeed.width;
        bool clickedSeed  = x >= seedLeft && x < seedRight && y >= seedTop && y < seedBottom;

        if (clickedLevel) {
            LOGI("SimpleChooseLevelScreen: level textbox clicked (%d,%d)\n", x, y);
            tLevelName.setFocus(minecraft);
            tSeed.loseFocus(minecraft);
        } else if (clickedSeed) {
            LOGI("SimpleChooseLevelScreen: seed textbox clicked (%d,%d)\n", x, y);
            tSeed.setFocus(minecraft);
            tLevelName.loseFocus(minecraft);
        } else {
            // click outside both fields -> blur both
            tLevelName.loseFocus(minecraft);
            tSeed.loseFocus(minecraft);
        }
    }

    // allow normal button and textbox handling too
    Screen::mouseClicked(x, y, buttonNum);
}

void SimpleChooseLevelScreen::buttonClicked( Button* button )
{
    if (hasChosen)
        return;

    if (button == bMore) {
        showMore = !showMore;
        column.offset = 0;
        tLevelName.loseFocus(minecraft);
        tSeed.loseFocus(minecraft);
        setupPositions();
        return;
    }

    if (button == bOptions || button == bWorld[7]) {
        showOptions = (button == bOptions);
        column.offset = 0;
        tLevelName.loseFocus(minecraft);
        tSeed.loseFocus(minecraft);
        setupPositions();
        return;
    }

    if (button == bRules || button == bRulesDone) {
        showRules = (button == bRules);
        column.offset = 0;
        tLevelName.loseFocus(minecraft);
        tSeed.loseFocus(minecraft);
        setupPositions();
        return;
    }

    if (button == bWeatherRule) {
        world.weatherCycle = !world.weatherCycle;
        updateOptionLabels();
        return;
    }

    if (button == bKeepRule) {
        world.keepInventory = !world.keepInventory;
        updateOptionLabels();
        return;
    }

    if (button == bCrouchRule) {
        world.crouchSprint = !world.crouchSprint;
        updateOptionLabels();
        return;
    }

    for (int i = 0; i < OPTION_BUTTONS; i++) {
        if (i == 7 || button != bWorld[i]) continue;
        if (i == 0) world.flat = !world.flat;
        if (i == 1) world.biome = (world.biome + 1) % 7;
        if (i == 2) world.noCaves = !world.noCaves;
        if (i == 3) world.noRavines = !world.noRavines;
        if (i == 4) world.noLakes = !world.noLakes;
        if (i == 5) world.noVegetation = !world.noVegetation;
        if (i == 6) world.bigTrees = !world.bigTrees;
        if (i == 8) world.noTrees = !world.noTrees;
        if (i == 9) world.noPassive = !world.noPassive;
        if (i == 10) world.noHostile = !world.noHostile;
        if (i == 11) cheatsEnabled = !cheatsEnabled;
        updateOptionLabels();
        return;
    }

    if (button == bGamemode) {
        gamemode ^= 1;
        bGamemode->msg = (gamemode == GameType::Survival) ? "Survival mode" : "Creative mode";
        return;
    }

    if (button == bCreate && !tLevelName.text.empty()) {
        int seed = getEpochTimeS();
        if (!tSeed.text.empty()) {
            std::string seedString = Util::stringTrim(tSeed.text);
            int tmpSeed;
            if (sscanf(seedString.c_str(), "%d", &tmpSeed) > 0) {
                seed = tmpSeed;
            } else {
                seed = Util::hashCode(seedString);
            }
        }
        std::string levelId = getUniqueLevelName(tLevelName.text);
        LevelSettings settings(seed, gamemode, cheatsEnabled);
        world.water = waterSlider.water();
        world.ores = oreSlider.ores();
        settings.world = world;
        minecraft->selectLevel(levelId, levelId, settings);
        minecraft->hostMultiplayer();
        minecraft->setScreen(new ProgressScreen());
        hasChosen = true;
        return;
    }

    if (button == bBack) {
        minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
    }
}

void SimpleChooseLevelScreen::keyPressed(int eventKey)
{
    if (eventKey == Keyboard::KEY_ESCAPE) {
        minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
        return;
    }
    // let base class handle navigation and text box keys
    Screen::keyPressed(eventKey);
}

bool SimpleChooseLevelScreen::handleBackEvent(bool isDown) {
	if (!isDown)
		minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
	return true; 
}

void SimpleChooseLevelScreen::mouseReleased(int x, int y, int buttonNum)
{
    waterSlider.mouseReleased(minecraft, x, y, buttonNum);
    oreSlider.mouseReleased(minecraft, x, y, buttonNum);
    // a drag scrolls; it must not press what it ends on
    if (narrow() && column.dragged && clickedButton) {
        clickedButton->released(x, y);
        clickedButton = NULL;
    }
    ChooseLevelScreen::mouseReleased(x, y, buttonNum);
}
