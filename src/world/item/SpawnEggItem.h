#ifndef NET_MINECRAFT_WORLD_ITEM__SpawnEggItem_H__
#define NET_MINECRAFT_WORLD_ITEM__SpawnEggItem_H__

#include "Item.h"

// One item for all mobs; the aux value is the MobTypes id.
class SpawnEggItem: public Item
{
	typedef Item super;
public:
	static const int NUM_MOBS = 9;
	static const int MOBS[NUM_MOBS];

	SpawnEggItem(int id);

	int getIcon(int auxValue);
	std::string getDescriptionId(const ItemInstance* instance) const;
	using super::getDescriptionId;

	bool useOn(ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ);
private:
	static int indexOf(int mobType);
};

#endif
