#include "PaneCraftingScreen.h"
#include "../ItemTabs.h"
#include "../touch/TouchStartMenuScreen.h"
#include "../../Screen.h"
#include "../../components/NinePatch.h"
#include "../../../Minecraft.h"
#include "../../../player/LocalPlayer.h"
#include "../../../renderer/Tesselator.h"
#include "../../../renderer/entity/ItemRenderer.h"
#include "../../../../world/item/Item.h"
#include "../../../../world/item/crafting/Recipes.h"
#include "../../../../world/item/ItemCategory.h"
#include "../../../../world/entity/player/Inventory.h"
#include "../../../../util/StringUtils.h"
#include "../../../../locale/I18n.h"
#include "../../../../world/entity/item/ItemEntity.h"
#include "../../../../world/level/Level.h"
#include "../../../../world/item/DyePowderItem.h"
#include "../../../../world/item/crafting/Recipe.h"
#include "network/RakNetInstance.h"
#include "network/packet/WantCreatePacket.h"
#include "platform/input/Keyboard.h"
#include <cstdint>
#include <iostream>
#include <string>

static NinePatchLayer* guiPaneFrame = NULL;

// ingredients sit in a row above the Craft! button
static const int IngredientsPerRow = 4;
static const int IngredientWidth = 21;
static const int IngredientHeight = 22;

const float BorderPixels = 6.0f;
const int   descFrameWidth = 100;

const int rgbActive = 0xfff0f0f0;
const int rgbInactive = 0xc0635558;
const int rgbInactiveShadow = 0xc0aaaaaa;

PaneCraftingScreen::PaneCraftingScreen(int craftingSize)
:	craftingSize(craftingSize),
	currentCategory(-1),
	currentItem(NULL),
	pane(NULL),
	btnCraft(1),
	numCategories(ItemTabs::COUNT)
{
}

PaneCraftingScreen::~PaneCraftingScreen() {
	for (unsigned int i = 0; i < _items.size(); ++i)
		delete _items[i];

	clearCategoryItems();

	delete pane;

	// statics
	delete guiPaneFrame;
}

void PaneCraftingScreen::init() {
	btnCraft.init(minecraft->textures);
	btnCraft.msg = "Craft!";

	buttons.push_back(&btnCraft);

	const bool cutter = numCategories == 1;
	const bool carried = !cutter && craftingSize == Recipe::SIZE_2X2;
	title = cutter? "Stonecutter" : carried? "Craft" : "Workbench";
	_frame.init(minecraft, buttons, carried? InventoryFrame::CRAFT : InventoryFrame::NONE, !cutter);

	// GUI patches
	NinePatchFactory builder(minecraft->textures, "gui/spritesheet.png");

	guiPaneFrame    = builder.createSymmetrical(IntRectangle(0, 20, 8, 8), 1, 2)->setExcluded(1 << 4);

	initCategories();
}

void PaneCraftingScreen::initCategories() {
	// one extra list holds everything, shown when no tab is picked
	_categories.resize(numCategories + 1);

	const RecipeList& all = Recipes::getInstance()->getRecipes();
	RecipeList filtered;
	filtered.reserve(all.size());

	// Apply size filter
	for (unsigned int i = 0; i < all.size(); ++i) {
		if (craftingSize >= all[i]->getCraftingSize())
			filtered.push_back(all[i]);
	}
	// Filter by subclass impl
	filterRecipes(filtered);

	// Add items from filtered recipes
	for (unsigned int i = 0; i < filtered.size(); ++i)
		addItem(filtered[i]);

	recheckRecipes();
}

void PaneCraftingScreen::setupPositions() {
	_frame.layout(width, height);
	const IntRectangle& room = _frame.content;

	btnCraft.setSize(88, 24);
	btnCraft.x = room.x + room.w - btnCraft.width - 2;

	paneRect.x = room.x + 2;
	paneRect.y = room.y + 3;
	paneRect.w = btnCraft.x - paneRect.x - 4;
	paneRect.h = room.h - 5;

	guiPaneFrame->setSize((float)paneRect.w + 2, (float)paneRect.h + 4);

	// nothing picked at first: show everything
	selectCategory(pane? currentCategory : (numCategories > 1? numCategories : 0));
}

void PaneCraftingScreen::tick() {
	if (minecraft->isOnline()) {
		// TODO: Make better algorithm
		static std::map<uint8_t, uint16_t> oldMap = {};
		std::map<uint8_t, uint16_t> newMap = {};

		for (int i = Inventory::MAX_SELECTION_SIZE; i < minecraft->player->inventory->getContainerSize(); ++i) {
			auto itm = minecraft->player->inventory->getItem(i);

			if (itm != NULL) {
				newMap[itm->id] += itm->count;
			}
		}

		if (oldMap != newMap) {
			oldMap = newMap;
			newMap = {};
			recheckRecipes();
		}
	}

	if (pane) pane->tick();
}

void PaneCraftingScreen::render(int xm, int ym, float a) {
	const int N = 5;
	static StopwatchNLast r(N);
	//renderBackground();
	Tesselator& t = Tesselator::instance;
	glDisable2(GL_DEPTH_TEST);
	glEnable2(GL_BLEND);
	_frame.draw(minecraft, title);
	glEnable2(GL_ALPHA_TEST);

	const int count = currentItem? (int)currentItem->neededItems.size() : 0;
	const int rows = Mth::Max(1, (count + IngredientsPerRow - 1) / IngredientsPerRow);
	const int top = _frame.content.y + 3;
	btnCraft.y = top + rows * IngredientHeight + 2;
	btnCraft.active = currentItem && currentItem->canCraft();

	// Buttons (Left side + crafting)
	super::render(xm, ym, a);

	// Mid
	r.start();
	// Blit frame
	guiPaneFrame->draw(t, (float)paneRect.x - 1, (float)paneRect.y - 2);
	if (pane) pane->render(xm, ym, a);
	r.stop();
	//r.printEvery(N, "test");

	const float slotBx = (float)btnCraft.x + 4;
	const float slotBy = (float)top;

	ItemInstance reqItem;
	// Right side
	if (currentItem) {
		t.beginOverride();
		for (unsigned int i = 0; i < currentItem->neededItems.size(); ++i) {
			const float xx = slotBx + IngredientWidth * (float)(i % IngredientsPerRow);
			const float yy = slotBy + IngredientHeight * (float)(i / IngredientsPerRow);
			CItem::ReqItem& req = currentItem->neededItems[i];
			reqItem = req.item;
			if (reqItem.getAuxValue() == -1) reqItem.setAuxValue(0);
			ItemRenderer::renderGuiItem(NULL, minecraft->textures, &reqItem, xx, yy, 16, 16, true);
		}
		t.endOverrideAndDraw();

		char buf[16];
		const float scale = 2.0f / 3.0f;
		const float invScale = 1.0f / scale;
		t.beginOverride();
		t.scale2d(scale, scale);
		for (unsigned int i = 0; i < currentItem->neededItems.size(); ++i) {
			const float xx =  4 + invScale * (slotBx + IngredientWidth * (float)(i % IngredientsPerRow));
			const float yy = 23 + invScale * (slotBy + IngredientHeight * (float)(i / IngredientsPerRow));
			CItem::ReqItem& req = currentItem->neededItems[i];

			int bufIndex = 0;
			bufIndex += Gui::itemCountItoa(&buf[bufIndex], req.has);
			strcpy(&buf[bufIndex], "/"); bufIndex += 1;
			bufIndex += Gui::itemCountItoa(&buf[bufIndex], req.item.count);

			buf[bufIndex] = 0;
			if (req.enough())
				minecraft->font->drawShadow(buf, xx, yy, rgbActive);
			else {
				minecraft->font->draw(buf, xx+1, yy+1, rgbInactiveShadow);
				minecraft->font->draw(buf, xx, yy, rgbInactive);
			}
		}
		t.resetScale();
		t.endOverrideAndDraw();

		//minecraft->font->drawWordWrap(currentItemDesc, rightBx + 2, (float)btnCraft.y + btnCraft.h + 6, descFrameWidth-4, rgbActive);
		minecraft->font->drawWordWrap(currentItemDesc, (float)btnCraft.x, (float)(btnCraft.y + btnCraft.height + 6), (float)btnCraft.width, rgbActive);
	}
	glEnable2(GL_DEPTH_TEST);
}

void PaneCraftingScreen::buttonClicked(Button* button) {
	if (button == &btnCraft)
		craftSelectedItem();

	if (_frame.clicked(minecraft, button)) return;

	// tapping the open filter again closes it
	const int category = _frame.filterOf(button);
	if (category >= 0)
		selectCategory(category == currentCategory? numCategories : category);
}

void PaneCraftingScreen::selectCategory( int category ) {
	currentCategory = category;
	_frame.showFilter(category);

	delete pane;
	const ItemList& list = _categories[category];
	pane = new ItemPane(this, minecraft->textures, paneRect, (int)list.size(), height, minecraft->height);
	pane->f = minecraft->font;

	currentItem = NULL;
	currentItemDesc = "";
	if (!list.empty()) {
		onItemSelected(category, list[0]);
		pane->setSelected(0, true);
	}
}

static void randomlyFillItemPack(ItemPack* ip, int numItems) {
	int added = 0;
	ItemInstance item(0, 1, 0);
	while (added < numItems) {
		int t = Mth::random(512);
		if (!Item::items[t]) continue;

		item.id = t;
		int id = ItemPack::getIdForItemInstance(&item);
		int count = Mth::random(10);
		for (int i = 0; i < count; ++i)
			ip->add(id);
		++added;
	}
}

static bool sortCanCraftPredicate(const CItem* a, const CItem* b) {
	// craftable first, then by name
	CItem* first = const_cast<CItem*>(a);
	CItem* second = const_cast<CItem*>(b);
	if (first->canCraft() != second->canCraft()) return first->canCraft();
	return a->sortText < b->sortText;
}

void PaneCraftingScreen::recheckRecipes() {
	ItemPack ip;

	if (minecraft->player && minecraft->player->inventory) {
		Inventory* inv = (minecraft->player)->inventory;

		for (int i = Inventory::MAX_SELECTION_SIZE; i < inv->getContainerSize(); ++i) {
			if (ItemInstance* item = inv->getItem(i))
				ip.add(ItemPack::getIdForItemInstance(item), item->count);
		}
	} else {
		randomlyFillItemPack(&ip, 50);
	}

	ip.print();

	Stopwatch w;
	w.start();

	for (unsigned int i = 0; i < _items.size(); ++i) {
		CItem* item = _items[i];
		item->neededItems.clear();
		item->setCanCraft(true);

		Recipe* recipe = item->recipe;
		item->inventoryCount = ip.getCount(ItemPack::getIdForItemInstance(&item->item));
		//item->maxBuildCount = recipe->getMaxCraftCount(ip);
		// Override the canCraft thing, since I'm too lazy
		// to fix the above (commented out) function
		std::vector<ItemInstance> items = recipe->getItemPack().getItemInstances();
		for (unsigned int j = 0; j < items.size(); ++j) {
			ItemInstance& jtem = items[j];
			int has = 0;
			if (!Recipe::isAnyAuxValue(&jtem) && (jtem.getAuxValue() == Recipe::ANY_AUX_VALUE)) {
				// If the aux value on the item matters, but the recipe says it doesn't,
				// use this override (by fetching all items with aux-ids 0-15)
				ItemInstance aux(jtem);
				for (int i = 0; i < 16; ++i) {
					aux.setAuxValue(i);
					has += ip.getCount(ItemPack::getIdForItemInstance(&aux));
				}
			} else {
				// Else just use the normal aux-value rules
				has = ip.getCount(ItemPack::getIdForItemInstance(&jtem));
			}
			CItem::ReqItem req(jtem, has);
			item->neededItems.push_back(req);
			item->setCanCraft(item->canCraft() && req.enough());
		}
	}
	w.stop();
	w.printEvery(1, "> craft ");

	for (unsigned int c = 0; c < _categories.size(); ++c)
		std::stable_sort(_categories[c].begin(), _categories[c].end(), sortCanCraftPredicate);

	// the list may have reordered under the highlight
	if (pane && currentItem && currentCategory >= 0 && currentCategory < (int)_categories.size()) {
		const ItemList& list = _categories[currentCategory];
		for (unsigned int i = 0; i < list.size(); ++i)
			if (list[i] == currentItem) pane->setSelected(i, true);
	}
}

void PaneCraftingScreen::addItem( Recipe* recipe )
{
	ItemInstance instance = recipe->getResultItem();
	Item* item = instance.getItem();
	CItem* ci = new CItem(instance, recipe, instance.getName());//item->getDescriptionId());
	if (item->id == Tile::cloth->id)
		ci->sortText = "Wool " + ci->text;
	if (item->id == Item::dye_powder->id)
		ci->sortText = "ZDye " + ci->text;
	_items.push_back(ci);

	if (numCategories > 1) {
		_categories[ItemTabs::tabOf(instance)].push_back(ci);
		_categories[numCategories].push_back(ci);
	} else if (item->category >= 0 && (categoryBitmasks[0] & item->category) != 0) {
		_categories[0].push_back(ci);
	}
}

void PaneCraftingScreen::onItemSelected(const ItemPane* forPane, int itemIndexInCurrentCategory) {
	if (currentCategory >= (int)_categories.size()) return;
	if (itemIndexInCurrentCategory >= (int)_categories[currentCategory].size()) return;
	onItemSelected(currentCategory, _categories[currentCategory][itemIndexInCurrentCategory]);
}

void PaneCraftingScreen::onItemSelected(int buttonIndex, CItem* item) {
	currentItem = item;
	currentItemDesc = I18n::getDescriptionString(currentItem->item);

}

void PaneCraftingScreen::clearCategoryItems()
{
	for (unsigned int i = 0; i < currentCategoryButtons.size(); ++i) {
		delete currentCategoryButtons[i];
	}
	currentCategoryButtons.clear();
}

void PaneCraftingScreen::keyPressed( int eventKey )
{
	if (eventKey == Keyboard::KEY_ESCAPE || eventKey == Keyboard::KEY_E) {
		minecraft->setScreen(NULL);
		//minecraft->grabMouse();
	} else {
		super::keyPressed(eventKey);
	}
}

void PaneCraftingScreen::craftSelectedItem()
{
	if (!currentItem)
		return;
    if (!currentItem->canCraft())
        return;

	ItemInstance resultItem = currentItem->item;

	if (minecraft->player) {
		if (minecraft->isOnline()) {
			WantCreatePacket packet(minecraft->player->entityId, resultItem.count, resultItem.getAuxValue(), resultItem.id);
			minecraft->raknetInstance->send(packet);
		}
		// Remove all items required for the recipe and ...
		for (unsigned int i = 0; i < currentItem->neededItems.size(); ++i) {
			CItem::ReqItem& req = currentItem->neededItems[i];

			// If the recipe allows any aux-value as ingredients, first deplete
			// aux == 0 from inventory. Since I'm not sure if this always is
			// correct, let's only do it for ingredient sandstone for now.
			ItemInstance toRemove = req.item;

			if (Tile::sandStone->id == req.item.id
			&& Recipe::ANY_AUX_VALUE == req.item.getAuxValue()) {
				toRemove.setAuxValue(0);
				toRemove.count = minecraft->player->inventory->removeResource(toRemove, true);
				toRemove.setAuxValue(Recipe::ANY_AUX_VALUE);
			}

			if (toRemove.count > 0) {
				minecraft->player->inventory->removeResource(toRemove);
			}
		}
		// ... add the new one! (in this order, to fill empty slots better)
		// if it doesn't fit, throw it on the ground!
		if (!minecraft->player->inventory->add(&resultItem)) {
			minecraft->player->drop(new ItemInstance(resultItem), false);
		}

		recheckRecipes();
	}
}

bool PaneCraftingScreen::renderGameBehind()
{
	return true;
}

bool PaneCraftingScreen::closeOnPlayerHurt() {
    return true;
}

void PaneCraftingScreen::filterRecipes(RecipeList& recipes) {
	for (int i = recipes.size() - 1; i >= 0; --i) {
		if (!filterRecipe(*recipes[i]))
			recipes.erase(recipes.begin() + i);
	}
}

const std::vector<CItem*>& PaneCraftingScreen::getItems(const ItemPane* forPane)
{
	return _categories[currentCategory];
}

void PaneCraftingScreen::setSingleCategoryAndIcon(int categoryBitmask, int categoryIcon) {
	assert(!minecraft && "setSingleCategoryAndIcon needs to be called from subclass constructor!\n");

	numCategories = 1;

	categoryBitmasks.clear();
	categoryBitmasks.push_back(categoryBitmask);
}

//
// Craft button
//
CraftButton::CraftButton( int id)
:	super(id, ""),
	bg(NULL),
	bgSelected(NULL),
	numItems(0)
{
}

CraftButton::~CraftButton()
{
	delete bg;
	delete bgSelected;
}

void CraftButton::setSize(float w, float h ) {
	this->width = (int)w;
	this->height = (int)h;

	if (bg && bgSelected) {
		bg->setSize(w, h);
		bgSelected->setSize(w, h);
	}
}

void CraftButton::init( Textures* textures)
{
	NinePatchFactory builder(textures, "gui/spritesheet.png");
	bg = builder.createSymmetrical(IntRectangle(112, 0, 8, 67), 2, 2);
	bgSelected = builder.createSymmetrical(IntRectangle(120, 0, 8, 67), 2, 2);
}

IntRectangle CraftButton::getItemPos( int i )
{
	return IntRectangle();
}

void CraftButton::renderBg(Minecraft* minecraft, int xm, int ym) {
	if (!bg || !bgSelected)
		return;
	//fill(x+1, y+1, x+w-1, y+h-1, 0xff999999);

	bool hovered = active && (minecraft->useTouchscreen()?
		(_currentlyDown && xm >= x && ym >= y && xm < x + width && ym < y + height) : isInside(xm, ym));

	if (hovered || selected)
		bgSelected->draw(Tesselator::instance, (float)x, (float)y);
	else
		bg->draw(Tesselator::instance, (float)x, (float)y);
}
