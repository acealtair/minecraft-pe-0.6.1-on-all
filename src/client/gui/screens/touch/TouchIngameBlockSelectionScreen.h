#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS_TOUCH__TouchIngameBlockSelectionScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS_TOUCH__TouchIngameBlockSelectionScreen_H__

#include "../../Screen.h"
#include "../../components/InventoryPane.h"
#include "../../components/Button.h"
#include "../../components/ScrollingPane.h"
#include "../../components/ItemPane.h"
#include "../../TweenData.h"
#include "../ItemTabs.h"
#include "../../../player/input/touchscreen/TouchAreaModel.h"
#include "../../../../AppPlatform.h"


namespace Touch {

class IngameBlockSelectionScreen :	public Screen,
									public IInventoryPaneCallback
{
	typedef Screen super;

public:
	IngameBlockSelectionScreen();
	virtual ~IngameBlockSelectionScreen();

	virtual void init() override;
	virtual void setupPositions() override;
	virtual void removed() override;

	void tick() override;
	void render(int xm, int ym, float a) override;

	bool hasClippingArea(IntRectangle& out) override;

	// IInventoryPaneCallback
	bool addItem(const InventoryPane* pane, int itemId) override;
	bool isAllowed(int slot) override;
	std::vector<const ItemInstance*> getItems(const InventoryPane* forPane) override;

	void buttonClicked(Button* button) override;
protected:
	virtual void mouseClicked(int x, int y, int buttonNum) override;
	virtual void mouseReleased(int x, int y, int buttonNum) override;

	// also support wheel scrolling
	virtual void mouseWheel(int dx, int dy, int xm, int ym) override;
private:
	void renderDemoOverlay();

	//int getLinearSlotId(int x, int y);
	int getSlotPosX(int slotX);
	int getSlotPosY(int slotY);
	int getSlotHeight();

private:
public:
	bool showsStatusBars() { return _frame.barsShown; }
private:
	int selectedItem;
	bool  _pendingClose;
	InventoryPane* _blockList;
	InventoryFrame _frame;

	int InventoryRows;
	int InventorySize;
	int InventoryColumns;

	void selectFilter(int filter);
	bool isDimmed(int slot);
	float pickedShare(const InventoryPane* pane, int slot);
	void shortcut(int inventorySlot);
	bool _armed;	// a hotbar slot was just tapped: the next item goes there
	int _picked, _pickedCount, _heldMs;
	std::vector<int> _shown;	// inventory slots listed under the open filter
};

}

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS_TOUCH__TouchIngameBlockSelectionScreen_H__*/
