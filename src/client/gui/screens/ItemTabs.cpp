#include "ItemTabs.h"
#include "../components/NinePatch.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../../world/item/Item.h"
#include "../../../world/level/tile/Tile.h"

namespace ItemTabs {

static bool in(int id, int from, int to) { return id >= from && id <= to; }

int tabOf( const ItemInstance& item ) {
	const int id = item.id;
	if (id >= 256) {
		// classic item ids
		if (in(id, 256, 259) || id == 261 || id == 262 || in(id, 267, 279) || in(id, 283, 286)
			|| in(id, 290, 294) || in(id, 298, 317) || id == 331 || id == 359 || id == 383)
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
