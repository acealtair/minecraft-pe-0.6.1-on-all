#include "ItemTabs.h"
#include "ArmorScreen.h"
#include "ScreenChooser.h"
#include "crafting/WorkbenchScreen.h"
#include "../Font.h"
#include "../Gui.h"
#include "../../gamemode/GameMode.h"
#include "../../../world/item/crafting/Recipe.h"
#include "../components/NinePatch.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../../world/item/Item.h"
#include "../../../world/level/tile/Tile.h"

namespace ItemTabs {

static bool in(int id, int from, int to) { return id >= from && id <= to; }

bool isRedstone( const ItemInstance& item ) {
	return item.id == Item::redStone->id || item.id == Tile::redstoneTorch->id || item.id == Tile::redstoneBlock->id;
}

int tabOf( const ItemInstance& item ) {
	const int id = item.id;
	if (isRedstone(item)) return WEAPONS;
	if (id >= 256) {
		// classic item ids
		if (in(id, 256, 259) || id == 261 || id == 262 || in(id, 267, 279) || in(id, 283, 286)
			|| in(id, 290, 294) || in(id, 298, 317) || id == 359 || id == 383)
			return WEAPONS;
		// painting, sign, doors, bed
		if (id == 321 || id == 323 || id == 324 || id == 330 || id == 355) return DECOR;
		return FOOD;
	}

	Tile* tile = Tile::tiles[id];
	if (tile == Tile::tnt) return WEAPONS;
	if (tile == Tile::coalOre || tile == Tile::ironOre || tile == Tile::goldOre || tile == Tile::emeraldOre
		|| tile == Tile::lapisOre || tile == Tile::redStoneOre || tile == Tile::netherReactor)
		return FOOD;
	if (tile == (Tile*)Tile::flower || tile == (Tile*)Tile::rose || tile == (Tile*)Tile::mushroom1
		|| tile == (Tile*)Tile::mushroom2 || tile == (Tile*)Tile::leaves || tile == (Tile*)Tile::tallgrass
		|| tile == Tile::sapling || tile == Tile::cactus || tile == Tile::bookshelf || tile == Tile::workBench
		|| tile == Tile::stonecutterBench || tile == Tile::chest || tile == Tile::furnace || tile == Tile::torch
		|| tile == Tile::ladder || tile == Tile::trapdoor || tile == Tile::fence || tile == Tile::fenceGate
		|| tile == Tile::thinGlass)
		return DECOR;
	return BUILD;
}

ItemInstance icon( int tab ) {
	if (tab == FOOD) return ItemInstance(Item::seeds_wheat);
	if (tab == WEAPONS) return ItemInstance(Item::sword_iron);
	if (tab == DECOR) return ItemInstance(Tile::bookshelf);
	if (tab == BUILD) return ItemInstance(Tile::redBrick);
	return ItemInstance(Tile::grass);
}

}

ItemTabButton::ItemTabButton( int id, const ItemInstance& icon, NinePatchLayer* normal, NinePatchLayer* pressed )
:	super(id, ""),
	isOpen(false),
	_icon(icon),
	_normal(normal),
	_pressed(pressed)
{
}

void ItemTabButton::renderBg( Minecraft* minecraft, int xm, int ym ) {
	const bool hovered = active && (minecraft->useTouchscreen()?
		(_currentlyDown && xm >= x && ym >= y && xm < x + width && ym < y + height) : isInside(xm, ym));

	NinePatchLayer* patch = (hovered || isOpen)? _pressed : _normal;
	patch->setSize((float)width, (float)height);
	patch->draw(Tesselator::instance, (float)x, (float)y);

	ItemRenderer::renderGuiItem(NULL, minecraft->textures, &_icon,
		(float)(x + (width - 16) / 2), (float)(y + (height - 16) / 2), 16, 16, false);
}

static const int TITLE = 18;

InventoryFrame::InventoryFrame()
:	_width(0), _height(0), _tab(NONE), _close(23, ""),
	_panel(NULL), _bezel(NULL), _slot(NULL), _slotPressed(NULL)
{
	_side[0] = _side[1] = _side[2] = NULL;
	barsShown = false;
}

InventoryFrame::~InventoryFrame() {
	for (int i = 0; i < 3; ++i)
		delete _side[i];
	for (unsigned int i = 0; i < _filters.size(); ++i)
		delete _filters[i];
	delete _panel;
	delete _bezel;
	delete _slot;
	delete _slotPressed;
}

void InventoryFrame::init( Minecraft* minecraft, std::vector<Button*>& buttons, int tab, bool filters ) {
	_tab = tab;
	NinePatchFactory builder(minecraft->textures, "gui/spritesheet.png");
	_panel = builder.createSymmetrical(IntRectangle(0, 0, 16, 16), 4, 4);
	_bezel = builder.createSymmetrical(IntRectangle(0, 20, 8, 8), 1, 2)->setExcluded(1 << 4);
	_slot = builder.createSymmetrical(IntRectangle(8, 32, 8, 8), 2, 2);
	_slotPressed = builder.createSymmetrical(IntRectangle(0, 32, 8, 8), 2, 2);

	ImageDef def;
	def.name = "gui/spritesheet.png";
	def.x = 0;
	def.y = 1;
	def.width = def.height = 18;
	def.setSrc(IntRectangle(60, 0, 18, 18));
	_close.setImageDef(def, true);
	_close.scaleWhenPressed = false;
	buttons.push_back(&_close);

	if (tab != NONE) {
		const ItemInstance icons[] = { ItemInstance(307, 1, 0),
			ItemInstance(Tile::workBench), ItemInstance(Tile::chest) };
		for (int i = 0; i < 3; ++i) {
			_side[i] = new ItemTabButton(20 + i, icons[i], _slot, _slotPressed);
			_side[i]->isOpen = i == tab;
			buttons.push_back(_side[i]);
		}
	}
	for (int i = 0; filters && i < ItemTabs::COUNT; ++i) {
		_filters.push_back(new ItemTabButton(100 + i, ItemTabs::icon(i), _slot, _slotPressed));
		buttons.push_back(_filters.back());
	}
}

void InventoryFrame::layout( int width, int height ) {
	_width = width;
	_height = height - 24;
	const int size = Mth::Min(32, (_height - 8) / 4);

	_close.width = _close.height = 19;
	// no columns at all: the panel takes the whole width
	const int margin = (_side[0] || !_filters.empty())? size : 0;
	_close.x = margin? width - 4 - (size + 19) / 2 : width - 27;
	_close.y = 4;

	// both columns sit in the middle of the screen, not of the panel
	const int top = Mth::Max(25, (height - 3 * size) / 2);
	for (int i = 0; i < 3 && _side[i]; ++i) {
		_side[i]->x = 4;
		_side[i]->y = top + i * size;
		_side[i]->width = _side[i]->height = size;
	}
	for (unsigned int i = 0; i < _filters.size(); ++i) {
		_filters[i]->x = width - size - 4;
		// kept clear of the close button above
		_filters[i]->y = Mth::Max(25, (height - (int)_filters.size() * size) / 2) + i * size;
		_filters[i]->width = _filters[i]->height = size;
	}
	content = IntRectangle(margin + 8, TITLE + 2, width - 2 * margin - 16, _height - TITLE - 6);
}

void InventoryFrame::draw( Minecraft* minecraft, const std::string& title ) {
	const int size = content.x - 8;
	_panel->setSize((float)(_width - 2 * size - 8), (float)_height);
	_panel->draw(Tesselator::instance, (float)(size + 4), 0);
	const int x = _width / 2 - minecraft->font->width(title) / 2;
	minecraft->font->drawShadow(title, (float)x, 6, 0xffffffff);

	const int left = size + 10;
	const int right = _width - size - 10;
	// an untitled window uses the bar for something else
	barsShown = !title.empty() && minecraft->gameMode->canHurtPlayer()
		&& !minecraft->options.getBooleanValue(OPTIONS_HIDEGUI)
		&& left + Gui::BAR_WIDTH + 4 <= x;
	if (barsShown)
		minecraft->gui.renderTitleBars(left, right, 5, _tab == ARMOR);
}

void InventoryFrame::drawBezel( int x, int y, int w, int h ) {
	_bezel->setSize((float)w, (float)h);
	_bezel->draw(Tesselator::instance, (float)x, (float)y);
}

bool InventoryFrame::clicked( Minecraft* minecraft, Button* button ) {
	if (button == &_close) {
		minecraft->setScreen(NULL);
		return true;
	}
	for (int i = 0; i < 3; ++i) {
		if (button != _side[i]) continue;
		if (i == _tab) return true;	// a tab cannot be unselected
		if (i == ARMOR) minecraft->setScreen(new ArmorScreen());
		else if (i == CRAFT) minecraft->setScreen(new WorkbenchScreen(Recipe::SIZE_2X2));
		else minecraft->screenChooser.setScreen(SCREEN_BLOCKSELECTION);
		return true;
	}
	return false;
}

int InventoryFrame::filterOf( const Button* button ) const {
	for (unsigned int i = 0; i < _filters.size(); ++i)
		if (button == _filters[i]) return (int)i;
	return -1;
}

void InventoryFrame::showFilter( int filter ) {
	for (unsigned int i = 0; i < _filters.size(); ++i)
		_filters[i]->isOpen = (int)i == filter;
}
