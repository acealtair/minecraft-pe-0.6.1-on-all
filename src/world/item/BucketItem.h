#ifndef NET_MINECRAFT_WORLD_ITEM__BucketItem_H__
#define NET_MINECRAFT_WORLD_ITEM__BucketItem_H__

#include "Item.h"

// content is the liquid tile the bucket places, or 0 for an empty bucket
class BucketItem: public Item
{
	typedef Item super;
public:
	BucketItem(int id, int content);
	bool useOn(ItemInstance* item, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ);
private:
	int content;
};

#endif
