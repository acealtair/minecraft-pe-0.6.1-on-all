#include "BucketItem.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/Tile.h"
#include "../phys/HitResult.h"

BucketItem::BucketItem(int id, int content)
:	super(id),
	content(content)
{
	maxStackSize = 1;
}

bool BucketItem::useOn(ItemInstance* item, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ)
{
	if (content == 0) {
		// the normal pick ray passes through liquids, so cast one that stops at them
		Vec3 eye(player->x, player->y, player->z);
		float dx = x + clickX - eye.x, dy = y + clickY - eye.y, dz = z + clickZ - eye.z;
		Vec3 end(eye.x + dx * 1.02f, eye.y + dy * 1.02f, eye.z + dz * 1.02f);
		HitResult hit = level->clip(eye, end, true);
		if (!hit.isHit()) return false;

		const Material* material = level->getMaterial(hit.x, hit.y, hit.z);
		if ((material != Material::water && material != Material::lava) || level->getData(hit.x, hit.y, hit.z) != 0)
			return false;

		Item* full = (material == Material::water) ? Item::bucket_water : Item::bucket_lava;
		level->setTile(hit.x, hit.y, hit.z, 0);
		if (!player->abilities.instabuild) item->id = full->id;
		return true;
	}

	if (face == 0) y--;
	if (face == 1) y++;
	if (face == 2) z--;
	if (face == 3) z++;
	if (face == 4) x--;
	if (face == 5) x++;

	if (y < 0 || y >= Level::DEPTH) return false;
	if (!level->isEmptyTile(x, y, z) && level->getMaterial(x, y, z)->isSolid()) return false;

	level->setTileAndData(x, y, z, content, 0);
	if (!player->abilities.instabuild) item->id = Item::bucket_empty->id;
	return true;
}
