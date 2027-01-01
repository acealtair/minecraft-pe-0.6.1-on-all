#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemTabs_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemTabs_H__

#include "../components/ImageButton.h"
#include "../../../world/item/ItemInstance.h"
#include "../components/ScrollingPane.h"
#include <string>
#include <vector>

class NinePatchLayer;

// The item tabs shared by crafting and the creative inventory
namespace ItemTabs {
	static const int FOOD = 0;		// seeds icon: food, ores, materials, odd things
	static const int WEAPONS = 1;	// sword: weapons, tools, armor, eggs, redstone
	static const int DECOR = 2;		// bookshelf
	static const int BUILD = 3;		// bricks
	static const int COUNT = 4;

	// redstone parts sit at the bottom of the weapons and armor tab
	bool isRedstone(const ItemInstance& item);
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

// The frame shared by the inventory, armor and crafting screens: a titled
// panel and close button, the Armor/Craft/Chest tabs on the left and the
// item filters on the right.
// The strip under the panel is left free for the hotbar.
class InventoryFrame
{
public:
	static const int ARMOR = 0;
	static const int CRAFT = 1;
	static const int CHEST = 2;
	static const int NONE = -1;	// opened from a block: no screen tabs

	InventoryFrame();
	~InventoryFrame();

	void init(Minecraft* minecraft, std::vector<Button*>& buttons, int tab, bool filters);
	void layout(int width, int height);
	void draw(Minecraft* minecraft, const std::string& title);
	void drawBezel(int x, int y, int w, int h);	// the one border every tab uses
	bool clicked(Minecraft* minecraft, Button* button);	// close and tabs
	bool isClose(const Button* button) const { return button == &_close; }
	int filterOf(const Button* button) const;	// -1 if not a filter
	void showFilter(int filter);

	IntRectangle content;	// inside the panel, under the title
	bool barsShown;	// the title bar had room for health and food
private:
	int _width, _height, _tab;
	ImageButton _close;
	ItemTabButton* _side[3];
	std::vector<ItemTabButton*> _filters;
	NinePatchLayer* _panel;
	NinePatchLayer* _bezel;
	NinePatchLayer* _slot;
	NinePatchLayer* _slotPressed;
};

#endif
