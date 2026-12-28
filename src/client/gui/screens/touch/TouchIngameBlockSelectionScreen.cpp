#include "TouchIngameBlockSelectionScreen.h"
#include "../crafting/WorkbenchScreen.h"
#include "../../Screen.h"
#include "../../components/ImageButton.h"
#include "../../components/InventoryPane.h"
#include "../../../gamemode/GameMode.h"
#include "../../../renderer/TileRenderer.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/gles.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/Textures.h"
#include "../../../Minecraft.h"
#include "../../../sound/SoundEngine.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"
#include "../../../../world/item/ItemInstance.h"
#include "../../../../world/entity/player/Player.h"
#include "../../../../world/item/crafting/Recipe.h"
#include "../../../player/input/touchscreen/TouchAreaModel.h"
#include "../ArmorScreen.h"
#include "../ItemTabs.h"
#include "../../components/NinePatch.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/level/tile/Tile.h"
#include <algorithm>

namespace Touch {

#if defined(__APPLE__)
    static const std::string demoVersionString("Not available in the Lite version");
#else
    static const std::string demoVersionString("Not available in the demo version");
#endif

#ifdef __APPLE__
    static const float BorderPixels = 4;
    #ifdef DEMO_MODE
        static const float BlockPixels = 22;
    #else
        static const float BlockPixels = 22;
    #endif
#else
    static const float BorderPixels = 4;
    static const float BlockPixels = 24;
#endif

static const int ItemSize = (int)(BlockPixels + 2*BorderPixels);

static const int Bx = 10; // Border Frame width
static const int By = 6; // Border Frame height
    
//
// Block selection screen
//
IngameBlockSelectionScreen::IngameBlockSelectionScreen() 
:	selectedItem(0),
	_blockList(NULL),
	_pendingClose(false),
	bArmor  (4, "Armor"),
	bDone   (3, ""),
	//bDone   (3, "Done"),
	bMenu   (2, "Menu"),
	bCraft  (1, "Craft"),
	bHeader (0, "Select blocks"),
	_bSideArmor(NULL), _bSideCraft(NULL), _bSideItems(NULL),
	_panel(NULL), _slot(NULL), _slotPressed(NULL),
	_creative(false)
{
}

IngameBlockSelectionScreen::~IngameBlockSelectionScreen()
{
	delete _blockList;
	for (unsigned int i = 0; i < _tabs.size(); ++i)
		delete _tabs[i];
	delete _bSideArmor;
	delete _bSideCraft;
	delete _bSideItems;
	delete _panel;
	delete _slot;
	delete _slotPressed;
}

static int lastTab = ItemTabs::COUNT;	// "All"

void IngameBlockSelectionScreen::initCreative()
{
	NinePatchFactory builder(minecraft->textures, "gui/spritesheet.png");
	_panel = builder.createSymmetrical(IntRectangle(0, 0, 16, 16), 4, 4);
	_slot = builder.createSymmetrical(IntRectangle(8, 32, 8, 8), 2, 2);
	_slotPressed = builder.createSymmetrical(IntRectangle(0, 32, 8, 8), 2, 2);

	ImageDef def;
	def.name = "gui/spritesheet.png";
	def.x = 0;
	def.y = 1;
	def.width = def.height = 18;
	def.setSrc(IntRectangle(60, 0, 18, 18));
	bDone.setImageDef(def, true);
	bDone.scaleWhenPressed = false;
	buttons.push_back(&bDone);

	_bSideArmor = new ItemTabButton(20, ItemInstance(307, 1, 0), _slot, _slotPressed);
	_bSideCraft = new ItemTabButton(21, ItemInstance(Tile::workBench), _slot, _slotPressed);
	_bSideItems = new ItemTabButton(22, ItemInstance(Tile::chest), _slot, _slotPressed);
	_bSideItems->isOpen = true;
	buttons.push_back(_bSideArmor);
	buttons.push_back(_bSideCraft);
	buttons.push_back(_bSideItems);

	for (int i = 0; i <= ItemTabs::COUNT; ++i) {
		_tabs.push_back(new ItemTabButton(100 + i, ItemTabs::icon(i), _slot, _slotPressed));
		buttons.push_back(_tabs.back());
	}
}

static int sideSize(int panelHeight) { return Mth::Min(32, (panelHeight - 8) / 5); }

void IngameBlockSelectionScreen::setupCreative()
{
	const int panelH = height - 24;	// the hotbar stays visible below
	const int size = sideSize(panelH);

	bDone.x = 4 + (size - 19) / 2;
	bDone.y = 4;
	bDone.width = bDone.height = 19;

	ItemTabButton* side[] = { _bSideArmor, _bSideCraft, _bSideItems };
	for (int i = 0; i < 3; ++i) {
		side[i]->x = 4;
		side[i]->y = 4 + (i + 1) * size;
		side[i]->width = side[i]->height = size;
	}
	for (unsigned int i = 0; i < _tabs.size(); ++i) {
		_tabs[i]->x = width - size - 4;
		_tabs[i]->y = 4 + i * size;
		_tabs[i]->width = _tabs[i]->height = size;
	}
	clippingArea.x = clippingArea.y = clippingArea.w = clippingArea.h = 0;
	selectTab(lastTab);
}

static bool byName(const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) {
	return a.first < b.first;
}

void IngameBlockSelectionScreen::selectTab(int tab)
{
	lastTab = tab;
	Inventory* inventory = minecraft->player->inventory;
	std::vector<std::pair<std::string, int> > found;
	for (int i = Inventory::MAX_SELECTION_SIZE; i < inventory->getContainerSize(); ++i) {
		ItemInstance* item = inventory->getItem(i);
		if (!item) continue;
		if (tab == ItemTabs::COUNT || ItemTabs::tabOf(*item) == tab)
			found.push_back(std::make_pair(item->getName(), i));
	}
	if (tab == ItemTabs::COUNT)
		std::stable_sort(found.begin(), found.end(), byName);

	_shown.clear();
	for (unsigned int i = 0; i < found.size(); ++i)
		_shown.push_back(found[i].second);
	for (unsigned int i = 0; i < _tabs.size(); ++i)
		_tabs[i]->isOpen = ((int)i == tab);

	const int panelH = height - 24;
	const int left = sideSize(panelH) + 10;
	const int room = width - 2 * left;
	InventoryColumns = Mth::Max(1, room / ItemSize);
	const int realWidth = InventoryColumns * ItemSize;
	IntRectangle rect((width - realWidth) / 2, 8, realWidth, panelH - 16);

	delete _blockList;
	_blockList = new InventoryPane(this, minecraft, rect, width, BorderPixels, (int)_shown.size(), ItemSize, (int)BorderPixels);
	_blockList->fillMarginX = 2;
	InventorySize = (int)_shown.size();
	InventoryRows = 1 + (InventorySize-1) / InventoryColumns;
	selectedItem = 0;
}

void IngameBlockSelectionScreen::init()
{
	_creative = minecraft->isCreativeMode();
	if (_creative) {
		initCreative();
		return;
	}

	Inventory* inventory = minecraft->player->inventory;

	//const int itemWidth = 2 * BorderPixels + 

	int maxWidth = width - Bx - Bx;
	InventoryColumns = maxWidth / ItemSize;
	const int realWidth = InventoryColumns * ItemSize;
	const int realBx = (width - realWidth) / 2;

	IntRectangle rect(realBx,
#ifdef __APPLE__
		24 + By - ((width==240)?1:0), realWidth, ((width==240)?1:0) + height-By-By-20-24);
#else
		24 + By, realWidth, height-By-By-20-24);
#endif

	_blockList = new InventoryPane(this, minecraft, rect, width, BorderPixels, inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE, ItemSize, (int)BorderPixels);
	_blockList->fillMarginX = realBx;

	//for (int i = 0; i < inventory->getContainerSize(); ++i)
		//LOGI("> %d - %s\n", i, inventory->getItem(i)? inventory->getItem(i)->getDescriptionId().c_str() : "<-->\n");

	// Grid indices are 0..N-1 for main inventory only; slots 0..MAX_SELECTION_SIZE-1 are hotbar links.
	InventorySize = inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE;
	InventoryRows = 1 + (InventorySize-1) / InventoryColumns;

    //
    // Buttons
    //
	ImageDef def;
	def.name = "gui/spritesheet.png";
	def.x = 0;
	def.y = 1;
	def.width = def.height = 18;
	def.setSrc(IntRectangle(60, 0, 18, 18));
	bDone.setImageDef(def, true);
    bDone.width = bDone.height = 19;

	bDone.scaleWhenPressed = false;

	buttons.push_back(&bHeader);
	buttons.push_back(&bDone);
	if (!minecraft->isCreativeMode()) {
		buttons.push_back(&bCraft);
		buttons.push_back(&bArmor);
	}
}

void IngameBlockSelectionScreen::setupPositions() {
	if (_creative) {
		setupCreative();
		return;
	}

	bHeader.y = bDone.y = bCraft.y = 0;
	bDone.x   = width -  bDone.width;
	bCraft.x  = 0;//width - bDone.w - bCraft.w;
	bCraft.width = bArmor.width = 48;
	bArmor.x = bCraft.width;

	if (minecraft->isCreativeMode()) {
		bHeader.x = 0;
		bHeader.width = width;// -  bDone.w;
		bHeader.xText = width/2; // Center of the screen
	} else {
		bHeader.x = bCraft.width + bArmor.width;
		bHeader.width = width - bCraft.width - bArmor.width;// -  bDone.w;
		bHeader.xText = bHeader.x + (bHeader.width - bDone.width) /2;
	}

	clippingArea.x = 0;
	clippingArea.w = minecraft->width;
	clippingArea.y = 0;
	clippingArea.h = (int)(Gui::GuiScale * 24);
}

void IngameBlockSelectionScreen::removed()
{
	minecraft->gui.inventoryUpdated();
}

int IngameBlockSelectionScreen::getSlotPosX(int slotX) {
    // @todo: Number of columns
	return width / 2 - InventoryColumns * 10 + slotX * 20 + 2;
}

int IngameBlockSelectionScreen::getSlotPosY(int slotY) {
	return height - 16 - 3 - 22 * 2 - 22 * slotY;
}

int IngameBlockSelectionScreen::getSlotHeight() {
	// same as non-touch implementation
	return 22;
}

void IngameBlockSelectionScreen::mouseClicked(int x, int y, int buttonNum) {
	_pendingClose = _blockList->_clickArea->isInside((float)x, (float)y);
	if (!_pendingClose)
		super::mouseClicked(x, y, buttonNum);
}

void IngameBlockSelectionScreen::mouseReleased(int x, int y, int buttonNum) {
	if (_pendingClose && _blockList->_clickArea->isInside((float)x, (float)y))
		minecraft->setScreen(NULL);
	else
		super::mouseReleased(x, y, buttonNum);
}

void IngameBlockSelectionScreen::mouseWheel(int dx, int dy, int xm, int ym)
{
	if (dy == 0) return;
	if (_blockList) {
		float amount = -dy * getSlotHeight();
		_blockList->scrollBy(0, amount);
	}
	int cols = InventoryColumns;
	int maxIndex = InventorySize - 1;
	int idx = selectedItem;
	if (dy > 0) {
		if (idx >= cols) idx -= cols;
	} else {
		if (idx + cols <= maxIndex) idx += cols;
	}
	selectedItem = idx;
}

bool IngameBlockSelectionScreen::addItem(const InventoryPane* pane, int itemId)
{
	Inventory* inventory = minecraft->player->inventory;
	if (_creative) {
		if (itemId < 0 || itemId >= (int)_shown.size()) return false;
		itemId = _shown[itemId];
	} else {
		itemId += Inventory::MAX_SELECTION_SIZE;
	}

	if (!inventory->getItem(itemId))
		return false;

	inventory->moveToSelectionSlot(0, itemId, true);

	inventory->selectSlot(0);
#ifdef __APPLE__
	minecraft->soundEngine->playUI("random.pop", 0.3f, 0.3f);//1.0f + 0.2f*(Mth::random()-Mth::random()));
#else
    minecraft->soundEngine->playUI("random.pop2", 1.0f, 0.3f);//1.0f + 0.2f*(Mth::random()-Mth::random()));
#endif

	// Flash the selected gui item
	minecraft->gui.flashSlot(inventory->selected);
    return true;
}

void IngameBlockSelectionScreen::tick()
{
	_blockList->tick();
	super::tick();
}

void IngameBlockSelectionScreen::render( int xm, int ym, float a )
{
	glDisable2(GL_DEPTH_TEST);
	glEnable2(GL_BLEND);

	if (_creative) {
		const int size = sideSize(height - 24);
		_panel->setSize((float)(width - 2 * size - 8), (float)(height - 24));
		_panel->draw(Tesselator::instance, (float)(size + 4), 0);
		Screen::render(xm, ym, a);
		_blockList->render(xm, ym, a);
		glEnable2(GL_DEPTH_TEST);
		return;
	}

	Screen::render(xm, ym, a);
	_blockList->render(xm, ym, a);

	// render frame
	IntRectangle& bbox = _blockList->rect;
	Tesselator::instance.colorABGR(0xffffffff);
	minecraft->textures->loadAndBindTexture("gui/itemframe.png");
	glEnable2(GL_BLEND);
	glColor4f2(1, 1, 1, 1);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	blit(0, bbox.y-By, 0, 0, width, bbox.h+By+By, 215, 256); // why bbox.h + 1*B?
	glDisable2(GL_BLEND);

	glEnable2(GL_DEPTH_TEST);
}

void IngameBlockSelectionScreen::renderDemoOverlay() {
#ifdef DEMO_MODE
	fill(	getSlotPosX(0) - 3, getSlotPosY(1) - 3,
			getSlotPosX(9) - 3, getSlotPosY(-1) - 3, 0xa0 << 24);

	const int centerX = (getSlotPosX(4) + getSlotPosX(5)) / 2;
	const int centerY = (getSlotPosY(0) + getSlotPosY(1)) / 2 + 5;
	drawCenteredString(minecraft->font, demoVersionString, centerX, centerY, 0xffffffff);
#endif /*DEMO_MODE*/
}

void IngameBlockSelectionScreen::buttonClicked(Button* button) {
	if (button->id == bDone.id)
		minecraft->setScreen(NULL);

    if (button->id == bMenu.id)
        minecraft->screenChooser.setScreen(SCREEN_PAUSE);

	if (button->id == bCraft.id)
		minecraft->setScreen(new WorkbenchScreen(Recipe::SIZE_2X2));

	if (button == &bArmor)
		minecraft->setScreen(new ArmorScreen());

	if (!_creative) return;
	if (button->id >= 100 && button->id <= 100 + ItemTabs::COUNT)
		selectTab(button->id - 100);
	else if (button == _bSideArmor)
		minecraft->setScreen(new ArmorScreen());
	else if (button == _bSideCraft)
		minecraft->setScreen(new WorkbenchScreen(Recipe::SIZE_2X2));
}

bool IngameBlockSelectionScreen::isAllowed( int slot )
{
	const int gridCount = _creative? (int)_shown.size() : minecraft->player->inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE;
	if (slot < 0 || slot >= gridCount)
		return false;

#ifdef DEMO_MODE
	if (slot >= (minecraft->isCreativeMode()? 28 : 27)) return false;
#endif
	return true;
}

bool IngameBlockSelectionScreen::hasClippingArea( IntRectangle& out )
{
	if (_creative) return false;
	out = clippingArea;
	return true;
}

std::vector<const ItemInstance*> IngameBlockSelectionScreen::getItems( const InventoryPane* forPane )
{
	std::vector<const ItemInstance*> out;
	if (_creative) {
		for (unsigned int i = 0; i < _shown.size(); ++i)
			out.push_back(minecraft->player->inventory->getItem(_shown[i]));
		return out;
	}
	for (int i = Inventory::MAX_SELECTION_SIZE; i < minecraft->player->inventory->getContainerSize(); ++i)
		out.push_back(minecraft->player->inventory->getItem(i));
	return out;
}

}
