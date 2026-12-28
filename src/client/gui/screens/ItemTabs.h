#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemTabs_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemTabs_H__

#include "../components/ImageButton.h"
#include "../../../world/item/ItemInstance.h"

class NinePatchLayer;

// The item tabs shared by crafting and the creative inventory
namespace ItemTabs {
	static const int FOOD = 0;		// seeds icon: food, ores, materials, odd things
	static const int WEAPONS = 1;	// sword: weapons, tools, armor, eggs, redstone
	static const int DECOR = 2;		// bookshelf
	static const int BUILD = 3;		// bricks
	static const int COUNT = 4;

	int tabOf(const ItemInstance& item);
	ItemInstance icon(int tab);		// COUNT gives the grass block of "All"
}

// square button with an item on it, pressed in while selected
class ItemTabButton: public ImageButton
{
	typedef ImageButton super;
public:
	ItemTabButton(int id, const ItemInstance& icon, NinePatchLayer* normal, NinePatchLayer* pressed);
	void renderBg(Minecraft* minecraft, int xm, int ym);
	bool isSecondImage(bool hovered) { return false; }

	bool isOpen;
private:
	ItemInstance _icon;
	NinePatchLayer* _normal;
	NinePatchLayer* _pressed;
};

#endif
