#include "ChestScreen.h"
#include "ItemMove.h"
#include "touch/TouchStartMenuScreen.h"
#include "../Screen.h"
#include "../components/NinePatch.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../../world/item/Item.h"
#include "../../../world/item/ItemCategory.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/entity/item/ItemEntity.h"
#include "../../../world/level/Level.h"
#include "../../../locale/I18n.h"
#include "../../../util/StringUtils.h"
#include "../../../network/packet/ContainerSetSlotPacket.h"
#include "../../../network/RakNetInstance.h"
#include "../../../world/level/tile/entity/TileEntity.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"
#include "../../../world/inventory/ContainerMenu.h"
#include "../../../util/Mth.h"

//static NinePatchLayer* guiPaneFrame = NULL;

static __inline void setIfNotSet(bool& ref, bool condition) {
	ref = (ref || condition);
}

template<typename T,typename V>
T* upcast(V* x) { return x; }

static int heldMs = -1;

const int   descFrameWidth = 100;

const int rgbActive = 0xfff0f0f0;
const int rgbInactive = 0xc0635558;
const int rgbInactiveShadow = 0xc0aaaaaa;

#ifdef __APPLE__
	static const float BorderPixels = 3;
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

ChestScreen::ChestScreen(Player* player, ChestTileEntity* chest)
:	super(new ContainerMenu(chest, chest->runningId)), //@huge @attn
	inventoryPane(NULL),
	chestPane(NULL),
	player(player),
	chest(chest),
	selectedSlot(-1),
	doRecreatePane(false)
{
}

ChestScreen::~ChestScreen() {
	delete inventoryPane;
	delete chestPane;

	delete menu;

	if (chest->clientSideOnly) {
		delete chest->pair;
		delete chest;
	}
}

void ChestScreen::init() {
	super::init();
	// a window from a block: no screen tabs, no filters
	_frame.init(minecraft, buttons, InventoryFrame::NONE, false);
	_picked = NULL;
}

void ChestScreen::setupPositions() {
	_frame.layout(width, height);
	setupPane();
}

void ChestScreen::tick() {
	if (inventoryPane)
		inventoryPane->tick();

	if (chestPane)
		chestPane->tick();

	if (doRecreatePane) {
		setupPane();
		doRecreatePane = false;
	}
}

void ChestScreen::handleRenderPane(Touch::InventoryPane* pane, Tesselator& t, int xm, int ym, float a) {
	if (pane) {
		int ms, id;
		pane->markerIndex = -1;
		if (pane->queryHoldTime(&id, &ms)) {
			heldMs = ms;
			FillingContainer* c = containerOf(pane);
			ItemInstance* item = c->getItem(id + c->getNumLinkedSlots());
			if (!_picked && ItemMove::has(item) && item->count > 1 && ms >= ItemMove::MinHoldMs) {
				pane->markerType = 1;
				pane->markerIndex = id;
				pane->markerShare = (float)ItemMove::countFor(item->count, ms) / item->count;
			}
		}

		pane->render(xm, ym, a);
		_frame.drawBezel(pane->rect.x - 1, pane->rect.y - 1, pane->rect.w + 2, pane->rect.h + 2);
		//LOGI("query-iv: %d, %d\n", gridId, heldMs);

	}
}

void ChestScreen::render(int xm, int ym, float a) {
	const int N = 5;
	static StopwatchNLast r(N);
	Tesselator& t = Tesselator::instance;
	glDisable2(GL_DEPTH_TEST);
	glEnable2(GL_BLEND);
	// each column is named in the title bar, so there is no title of its own
	_frame.draw(minecraft, "");
	glEnable2(GL_ALPHA_TEST);
	super::render(xm, ym, a);

	if (chestPane && inventoryPane) {
		drawCenteredString(minecraft->font, chest->getContainerSize() > 27? "Large Chest" : "Chest",
			chestPane->rect.x + chestPane->rect.w / 2 - 8, 6, 0xffffffff);
		// kept clear of the close button
		drawCenteredString(minecraft->font, "Inventory",
			inventoryPane->rect.x + inventoryPane->rect.w / 2, 6, 0xffffffff);
	}

	heldMs = -1;

	handleRenderPane(inventoryPane, t, xm, ym, a);
	handleRenderPane(chestPane, t, xm, ym, a);

	glEnable2(GL_DEPTH_TEST);
	minecraft->textures->loadAndBindTexture("gui/spritesheet.png");
}

void ChestScreen::buttonClicked(Button* button) {
	if (_frame.isClose(button)) {
		minecraft->player->closeContainer();
	}
}

FillingContainer* ChestScreen::containerOf(const Touch::InventoryPane* pane) {
	return pane == inventoryPane? upcast<FillingContainer>(minecraft->player->inventory)
		: upcast<FillingContainer>(chest);
}

float ChestScreen::pickedShare(const Touch::InventoryPane* pane, int slot) {
	FillingContainer* c = containerOf(pane);
	const int real = slot + c->getNumLinkedSlots();
	if (_picked != c || _pickedSlot != real) return -1;
	ItemInstance* item = c->getItem(real);
	return ItemMove::has(item)? Mth::Min(1.0f, (float)_pickedCount / item->count) : -1;
}

bool ChestScreen::addItem(const Touch::InventoryPane* forPane, int itemIndex) {
	FillingContainer* c = containerOf(forPane);
	const int slot = itemIndex + c->getNumLinkedSlots();
	const int held = heldMs;
	heldMs = -1;

	// a double tap gathers the matching stacks on that side into this one
	if (ItemMove::doubleTap(c, slot) && ItemMove::has(c->getItem(slot))
			&& !(minecraft->isCreativeMode() && c != upcast<FillingContainer>(chest))) {
		_picked = NULL;
		const int first = c == upcast<FillingContainer>(chest)? 0 : Inventory::MAX_SELECTION_SIZE;
		if (!ItemMove::gather(c, first, c->getContainerSize(), slot)) return false;
		if (c == upcast<FillingContainer>(chest)) {
			for (int i = 0; i < chest->getContainerSize(); ++i) {
				ItemInstance* item = chest->getItem(i);
				ContainerSetSlotPacket p(menu->containerId, i, ItemMove::has(item)? *item : ItemInstance());
				minecraft->raknetInstance->send(p);
			}
		}
		return true;
	}

	if (!_picked) {
		ItemInstance* item = c->getItem(slot);
		if (!ItemMove::has(item)) return false;
		_picked = c;
		_pickedSlot = slot;
		_pickedCount = ItemMove::countFor(item->count, held);
		return true;
	}

	FillingContainer* from = _picked;
	_picked = NULL;
	const bool creative = minecraft->isCreativeMode();
	FillingContainer* inventory = upcast<FillingContainer>(minecraft->player->inventory);
	if (!ItemMove::move(from, _pickedSlot, c, slot, _pickedCount,
			creative && from == inventory, creative && c == inventory))
		return false;

	// the server only needs to hear about the chest's side
	FillingContainer* changed[2] = { from, c };
	const int slots[2] = { _pickedSlot, slot };
	for (int i = 0; i < 2; ++i) {
		if (changed[i] != upcast<FillingContainer>(chest)) continue;
		ItemInstance* item = chest->getItem(slots[i]);
		ContainerSetSlotPacket p(menu->containerId, slots[i], ItemMove::has(item)? *item : ItemInstance());
		minecraft->raknetInstance->send(p);
	}
	return true;
}

bool ChestScreen::isAllowed( int slot )
{
	return true;
}

std::vector<const ItemInstance*> ChestScreen::getItems( const Touch::InventoryPane* forPane )
{
	if (forPane == inventoryPane) {
		for (int i = Inventory::MAX_SELECTION_SIZE, j = 0; i < minecraft->player->inventory->getContainerSize(); ++i, ++j)
			inventoryItems[j] = minecraft->player->inventory->getItem(i);
		return inventoryItems;
	}
	else {
		for (int i = 0; i < chest->getContainerSize(); ++i)
			chestItems[i] = chest->getItem(i);
		return chestItems;
	}
}


void ChestScreen::setupPane()
{
	inventoryItems.clear();
	for (int i = Inventory::MAX_SELECTION_SIZE; i < minecraft->player->inventory->getContainerSize(); ++i) {
		ItemInstance* item = minecraft->player->inventory->getItem(i);
		/*if (!item || item->isNull()) continue;*/
		inventoryItems.push_back(item);
	}
	chestItems.clear();
	for (int i = 0; i < chest->getContainerSize(); ++i) {
		ItemInstance* item = chest->getItem(i);
		/*if (!item || item->isNull()) continue;*/
		chestItems.push_back(item);
	}

	// what you carry on the left, the chest on the right
	const IntRectangle& room = _frame.content;
	const int half = (room.w - 8) / 2;
	const int columns = Mth::Max(1, half / ItemSize);
	const int paneWidth = columns * ItemSize;
	const int inset = (half - paneWidth) / 2;
	IntRectangle left(room.x + inset + 2, room.y + 5, paneWidth, room.h - 8);
	IntRectangle right(left.x + half + 4, left.y, paneWidth, left.h);
	IntRectangle rect = left;

	if (inventoryPane) delete inventoryPane;
	inventoryPane = new Touch::InventoryPane(this, minecraft, rect, paneWidth, BorderPixels, minecraft->player->inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE, ItemSize, (int)BorderPixels);
	inventoryPane->fillMarginX = 0;
	inventoryPane->fillMarginY = 0;
	panesBbox = left;
	panesBbox.w = right.x + right.w - left.x;
	rect = right;

	if (chestPane) delete chestPane;
	chestPane = new Touch::InventoryPane(this, minecraft, rect, paneWidth, BorderPixels, chest->getContainerSize(), ItemSize, (int)BorderPixels);
	chestPane->fillMarginX = 0;
	chestPane->fillMarginY = 0;
	LOGI("Creating new panes\n:"
		"          Inventory %d %p\n"
		"          Chest     %d %p\n", (int)inventoryItems.size(), inventoryPane, (int)chestItems.size(), chestPane);
}
