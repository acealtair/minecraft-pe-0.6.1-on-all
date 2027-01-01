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
#include "../ItemMove.h"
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
	_picked(-1),
	_pickedCount(0),
	_heldMs(-1)
{
}

IngameBlockSelectionScreen::~IngameBlockSelectionScreen()
{
	delete _blockList;
}

static int lastFilter = ItemTabs::COUNT;	// none picked: everything

static bool byName(const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) {
	return a.first < b.first;
}

void IngameBlockSelectionScreen::selectFilter(int filter)
{
	lastFilter = filter;
	Inventory* inventory = minecraft->player->inventory;
	std::vector<std::pair<std::string, int> > found;
	for (int i = Inventory::MAX_SELECTION_SIZE; i < inventory->getContainerSize(); ++i) {
		ItemInstance* item = inventory->getItem(i);
		// survival keeps its empty slots on show
		if (!item) {
			if (!minecraft->isCreativeMode()) found.push_back(std::make_pair(std::string(), i));
			continue;
		}
		if (filter == ItemTabs::COUNT || ItemTabs::tabOf(*item) == filter)
			found.push_back(std::make_pair(item->getName(), i));
	}
	// the creative list reads best by name, a survival one stays as carried
	if (filter == ItemTabs::COUNT && minecraft->isCreativeMode())
		std::stable_sort(found.begin(), found.end(), byName);
	if (filter == ItemTabs::WEAPONS)
		std::stable_partition(found.begin(), found.end(), [inventory](const std::pair<std::string, int>& e) {
			return !ItemTabs::isRedstone(*inventory->getItem(e.second));
		});

	_shown.clear();
	for (unsigned int i = 0; i < found.size(); ++i)
		_shown.push_back(found[i].second);
	_frame.showFilter(filter);

	const IntRectangle& room = _frame.content;
	InventoryColumns = Mth::Max(1, room.w / ItemSize);
	const int realWidth = InventoryColumns * ItemSize;
	IntRectangle rect((width - realWidth) / 2, room.y + 3, realWidth, room.h - 5);

	delete _blockList;
	_blockList = new InventoryPane(this, minecraft, rect, width, BorderPixels, (int)_shown.size(), ItemSize, (int)BorderPixels);
	_blockList->fillMarginX = _blockList->fillMarginY = 0;
	InventorySize = (int)_shown.size();
	InventoryRows = 1 + (InventorySize-1) / InventoryColumns;
	selectedItem = 0;
}

void IngameBlockSelectionScreen::init()
{
	// only the long creative list needs filters
	_frame.init(minecraft, buttons, InventoryFrame::CHEST, minecraft->isCreativeMode());
}

void IngameBlockSelectionScreen::setupPositions() {
	_frame.layout(width, height);
	selectFilter(minecraft->isCreativeMode()? lastFilter : ItemTabs::COUNT);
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
	// tapping the hotbar picks the slot the next item goes to
	const int slot = minecraft->gui.getSlotIdAt(Mouse::getX(), Mouse::getY());
	if (slot >= 0 && slot < minecraft->gui.getNumSlots() - 1) {
		Inventory* inventory = minecraft->player->inventory;
		inventory->selectSlot(slot);
		if (_picked >= 0) {
			shortcut(_picked);
			_picked = -1;
		} else {
			// tapping the hotbar with nothing picked up clears that slot
			inventory->linkedSlots[slot].inventorySlot = -1;
		}
		_pendingClose = false;
		return;
	}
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
	if (itemId < 0 || itemId >= (int)_shown.size()) return false;
	itemId = _shown[itemId];

	const int held = _heldMs;
	_heldMs = -1;
	ItemInstance* item = inventory->getItem(itemId);

	const bool creative = minecraft->isCreativeMode();
	const bool twice = ItemMove::doubleTap(inventory, itemId);
	// a double tap gathers the matching stacks into this one
	if (twice && !creative && ItemMove::has(item)) {
		_picked = -1;
		int links[Inventory::MAX_SELECTION_SIZE];
		for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i)
			links[i] = inventory->linkedSlots[i].inventorySlot;
		ItemMove::gather(inventory, Inventory::MAX_SELECTION_SIZE, inventory->getContainerSize(), itemId);
		followLinks(links, itemId, -1);
		return true;
	}

	// the creative list can't be rearranged: picking there is only for the hotbar
	if (_picked < 0 || creative) {
		if (_picked == itemId) {
			_picked = -1;
			return true;
		}
		if (!ItemMove::has(item)) return false;
		_picked = itemId;
		_pickedCount = ItemMove::countFor(item->count, held);
		return true;
	}

	const int from = _picked;
	_picked = -1;
	// hotbar shortcuts follow their items around
	int links[Inventory::MAX_SELECTION_SIZE];
	for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i)
		links[i] = inventory->linkedSlots[i].inventorySlot;
	// tapping it again puts it back
	if (from == itemId) return true;
	ItemInstance* source = inventory->getItem(from);
	const bool swapped = ItemMove::has(source) && ItemMove::has(item)
		&& !ItemInstance::isStackable(source, item);
	if (!ItemMove::move(inventory, from, inventory, itemId, _pickedCount, false, false))
		return false;
	followLinks(links, itemId, swapped? from : -1);
	return true;
}

// links were saved before items moved into 'into'; 'swappedFrom' traded places with it
void IngameBlockSelectionScreen::followLinks(int* links, int into, int swappedFrom)
{
	Inventory* inventory = minecraft->player->inventory;
	bool targetLinked = false;
	for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i)
		targetLinked = targetLinked || links[i] == into;
	for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i) {
		if (swappedFrom >= 0 && links[i] == swappedFrom) links[i] = into;
		else if (swappedFrom >= 0 && links[i] == into) links[i] = swappedFrom;
		else if (links[i] >= 0 && !ItemMove::has(inventory->getItem(links[i]))) {
			links[i] = targetLinked? -1 : into;
			targetLinked = true;
		}
		inventory->linkedSlots[i].inventorySlot = links[i];
	}
}

void IngameBlockSelectionScreen::shortcut(int itemId)
{
	Inventory* inventory = minecraft->player->inventory;
	// if another slot already had it, that one takes what the selected slot held
	const int previous = inventory->linkedSlots[inventory->selected].inventorySlot;
	for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i)
		if (i != inventory->selected && inventory->linkedSlots[i].inventorySlot == itemId)
			inventory->linkedSlots[i].inventorySlot = previous;
	inventory->moveToSelectionSlot(inventory->selected, itemId, false);
#ifdef __APPLE__
	minecraft->soundEngine->playUI("random.pop", 0.3f, 0.3f);
#else
	minecraft->soundEngine->playUI("random.pop2", 1.0f, 0.3f);
#endif
	// Flash the selected gui item
	minecraft->gui.flashSlot(inventory->selected);
}

float IngameBlockSelectionScreen::pickedShare(const InventoryPane* pane, int slot)
{
	if (slot < 0 || slot >= (int)_shown.size() || _shown[slot] != _picked) return -1;
	if (minecraft->isCreativeMode()) return 0;
	ItemInstance* item = minecraft->player->inventory->getItem(_picked);
	return ItemMove::has(item)? Mth::Min(1.0f, (float)_pickedCount / item->count) : -1;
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

	_frame.draw(minecraft, "Inventory");
	Screen::render(xm, ym, a);
	int id, ms;
	_blockList->markerIndex = -1;
	if (_blockList->queryHoldTime(&id, &ms) && id >= 0 && id < (int)_shown.size()) {
		_heldMs = ms;
		ItemInstance* item = minecraft->player->inventory->getItem(_shown[id]);
		if (!minecraft->isCreativeMode() && _picked < 0
				&& ItemMove::has(item) && item->count > 1 && ms >= ItemMove::MinHoldMs) {
			_blockList->markerType = 1;
			_blockList->markerIndex = id;
			_blockList->markerShare = (float)ItemMove::countFor(item->count, ms) / item->count;
		}
	}
	_blockList->render(xm, ym, a);
	// the border hugs the tiles; what is left over belongs to the window
	const IntRectangle& room = _frame.content;
	const int tiles = InventoryColumns * ItemSize;
	_frame.drawBezel((width - tiles) / 2 - 2, room.y + 1, tiles + 4, room.h - 1);
	glEnable2(GL_DEPTH_TEST);
}

// items that are on the hotbar are drawn half transparent
bool IngameBlockSelectionScreen::isDimmed(int slot)
{
	if (slot < 0 || slot >= (int)_shown.size()) return false;
	Inventory* inventory = minecraft->player->inventory;
	// the last link sits behind the "..." button, so it isn't on show
	for (int i = 0; i < Inventory::MAX_SELECTION_SIZE - 1; ++i)
		if (inventory->linkedSlots[i].inventorySlot == _shown[slot]) return true;
	return false;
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
	if (_frame.clicked(minecraft, button)) return;
	const int filter = _frame.filterOf(button);
	// tapping the open filter again closes it
	if (filter >= 0) selectFilter(filter == lastFilter? ItemTabs::COUNT : filter);
}

bool IngameBlockSelectionScreen::isAllowed( int slot )
{
	if (slot < 0 || slot >= (int)_shown.size())
		return false;

#ifdef DEMO_MODE
	if (slot >= (minecraft->isCreativeMode()? 28 : 27)) return false;
#endif
	return true;
}

bool IngameBlockSelectionScreen::hasClippingArea( IntRectangle& out )
{
	return false;
}

std::vector<const ItemInstance*> IngameBlockSelectionScreen::getItems( const InventoryPane* forPane )
{
	std::vector<const ItemInstance*> out;
	for (unsigned int i = 0; i < _shown.size(); ++i)
		out.push_back(minecraft->player->inventory->getItem(_shown[i]));
	return out;
}

}
