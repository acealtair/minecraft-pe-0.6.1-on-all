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
    bHeader(nullptr),
    bGamemode(nullptr),
    bCheats(nullptr),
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
    delete bCheats;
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
        bCheats  = new Touch::TButton(4, "Cheats: Off");
        bCreate  = new Touch::TButton(3, I18n::get("selectWorld.create"));
    } else {
        bGamemode = new Button(1, I18n::get("selectWorld.gameMode.survival"));
        bCheats  = new Button(4, "Cheats: Off");
        bCreate  = new Button(3, I18n::get("Create"));
    }

    buttons.push_back(bHeader);
    buttons.push_back(bBack);
    buttons.push_back(bGamemode);
    buttons.push_back(bCheats);
    buttons.push_back(bCreate);

    tabButtons.push_back(bGamemode);
    tabButtons.push_back(bCheats);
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
    bCheats->width = buttonWidth;
    bOptions->width = buttonWidth;

    bGamemode->x = centerX - totalButtonWidth / 2;
    bCheats->x = bGamemode->x + buttonWidth + buttonSpacing;

    // compute vertical centre for buttons in remaining space
    {
        int bottomPad = 20;
        int availTop = buttonHeight + 20 + 30 + 10; // just below seed
        int availBottom = height - bottomPad - bCreate->height - 10; // leave some gap before create
        int availHeight = availBottom - availTop;
        if (availHeight < 0) availHeight = 0;
        int y = availTop + (availHeight - bGamemode->height) / 2;
        bGamemode->y = y;
        bCheats->y = y;
        bOptions->y = y;
    }
    bOptions->x = bCheats->x + buttonWidth + buttonSpacing;

    bCreate->width = 100;
    bCreate->x = centerX - bCreate->width / 2;
    int bottomPadding = 20;
    bCreate->y = height - bottomPadding - bCreate->height;

    // two columns: toggles first, then the water slider row and "Done"
    static const int order[] = { 0, 1, 2, 3, 4, 8, 5, 6 };
    for (int k = 0; k < 8; k++) {
        Button* b = bWorld[order[k]];
        b->width = 164;
        b->x = (k % 2 == 0) ? centerX - 166 : centerX + 2;
        b->y = buttonHeight + 4 + (k / 2) * (b->height + 3);
    }
    const int lastRow = buttonHeight + 4 + 4 * (bWorld[0]->height + 3);
    waterSlider.x = showOptions ? centerX - 166 : -10000;
    waterSlider.y = lastRow + 4;
    waterSlider.width = 190;
    waterSlider.height = 18;
    bWorld[7]->width = 120;
    bWorld[7]->x = centerX + 44;
    bWorld[7]->y = lastRow;

    // only one page is shown: move the other one off screen
    const int away = -10000;
    if (showOptions) {
        bGamemode->x = bCheats->x = bOptions->x = bCreate->x = away;
        tLevelName.x = tSeed.x = away;
    } else {
        for (auto* b : bWorld) b->x = away;
    }
}

void SimpleChooseLevelScreen::tick()
{
    waterSlider.tick(minecraft);
    // let any textboxes handle their own blinking/input
    for (auto* tb : textBoxes)
        tb->tick(minecraft);
}

void SimpleChooseLevelScreen::render( int xm, int ym, float a )
{
    renderDirtBackground(0);
    glEnable2(GL_BLEND);

    const char* modeDesc = NULL;
    if (gamemode == GameType::Survival) {
        modeDesc = "Mobs, health and gather resources";
    } else if (gamemode == GameType::Creative) {
        modeDesc = "Unlimited resources and flying";
    }
    if (showOptions) waterSlider.render(minecraft, xm, ym);
    if (modeDesc && !showOptions) {
        drawCenteredString(minecraft->font, modeDesc, width / 2, bGamemode->y + bGamemode->height + 4, 0xffcccccc);
    }

    if (!showOptions) drawString(minecraft->font, "World name:", tLevelName.x, tLevelName.y - Font::DefaultLineHeight - 2, 0xffcccccc);
    if (!showOptions) drawString(minecraft->font, "World seed:", tSeed.x, tSeed.y - Font::DefaultLineHeight - 2, 0xffcccccc);

    Screen::render(xm, ym, a);
    glDisable2(GL_BLEND);
}

// mouse clicks should also manage textbox focus explicitly
void SimpleChooseLevelScreen::mouseClicked(int x, int y, int buttonNum)
{
    if (showOptions) waterSlider.mouseClicked(minecraft, x, y, buttonNum);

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

    if (button == bOptions || button == bWorld[7]) {
        showOptions = (button == bOptions);
        tLevelName.loseFocus(minecraft);
        tSeed.loseFocus(minecraft);
        setupPositions();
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
        updateOptionLabels();
        return;
    }

    if (button == bGamemode) {
        gamemode ^= 1;
        bGamemode->msg = (gamemode == GameType::Survival) ? "Survival mode" : "Creative mode";
        return;
    }

    if (button == bCheats) {
        cheatsEnabled = !cheatsEnabled;
        bCheats->msg = cheatsEnabled ? "Cheats: On" : "Cheats: Off";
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
    ChooseLevelScreen::mouseReleased(x, y, buttonNum);
}
