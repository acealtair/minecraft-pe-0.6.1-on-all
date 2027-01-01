#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__

//package net.minecraft.world.entity.player;

#include "../../inventory/FillingContainer.h"
#include <vector>
#include <utility>
#include "../../item/ItemInstance.h"

class Tile;
class Entity;
class Player;
class ListTag;
class CompoundTag;

class Inventory: public FillingContainer
{
	typedef FillingContainer super;
public:
	static const int INVENTORY_SIZE_DEMO = 27;
	static const int MAX_SELECTION_SIZE = 10; // Including "More..." right now
	static const int POP_TIME_DURATION = 5;

    Inventory(Player* player, bool creativeMode);
	~Inventory();

	void clearInventoryWithDefault();

	// switching game mode keeps the survival items aside until switching back
	void			setCreative(bool creative);
	bool			isCreative() const { return _isCreative; }
	ListTag*		saveSurvival(ListTag* list);
	void			loadSurvival(ListTag* list);
	// creative items are endless, so only the hotbar choice is kept
	ListTag*		saveHotbar(ListTag* list);
	void			loadHotbar(ListTag* list);
	//
	// Selection slots
	//
	void			selectSlot(int slot);
    ItemInstance*	getSelected();
    
	static int		getSelectionSize();
	// Special for this "selection based" inventory
	bool			moveToSelectionSlot(int selectionSlot, int inventorySlot, bool propagate);
	bool			moveToSelectedSlot(int inventorySlot, bool propagate);
	bool			moveToEmptySelectionSlot(int inventorySlot);

	bool			removeItem(const ItemInstance* samePtr);

	void			doDrop(ItemInstance* item, bool randomly);
	bool			stillValid(Player* player);
	bool			add(ItemInstance* item);

	int				getAttackDamage(Entity* entity);
	float			getDestroySpeed(Tile* tile);
	bool			canDestroy(Tile* tile);

	void print();
private:
	void			setupDefault();
	// saved slot number and item, only filled while in creative
	std::vector<std::pair<int, ItemInstance> > _stash;
public:
	//ItemList armor;

    int selected;
    Player* player;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__*/
