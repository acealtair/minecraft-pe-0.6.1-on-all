#include "ChestTile.h"
#include "entity/ChestTileEntity.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../Facing.h"
#include "../../entity/item/ItemEntity.h"

ChestTile::ChestTile( int id )
:	super(id, Material::wood)
{
	tex = 10 + 16;
	setShape(0, 0, 0, 1, 1, 1);
}

bool ChestTile::isSolidRender()
{
	return true;
}

bool ChestTile::isCubeShaped()
{
	return true;
}

int ChestTile::getRenderShape()
{
	return super::getRenderShape();
	//return Tile::SHAPE_ENTITYTILE_ANIMATED;
}

void ChestTile::onPlace( Level* level, int x, int y, int z )
{
	super::onPlace(level, x, y, z);
	recalcLockDir(level, x, y, z);

	//@fullchest
	//int n = level->getTile(x, y, z - 1); // face = 2
	//int s = level->getTile(x, y, z + 1); // face = 3
	//int w = level->getTile(x - 1, y, z); // face = 4
	//int e = level->getTile(x + 1, y, z); // face = 5
	//if (n == id) recalcLockDir(level, x, y, z - 1);
	//if (s == id) recalcLockDir(level, x, y, z + 1);
	//if (w == id) recalcLockDir(level, x - 1, y, z);
	//if (e == id) recalcLockDir(level, x + 1, y, z);
}

// Data is the facing (2-5), plus JOINED on the half of a double chest that
// has the higher x or z. The halves sit side by side, across the facing.
static const int JOINED = 8;

static void sideAxis(int facing, int& dx, int& dz)
{
	dx = (facing == Facing::NORTH || facing == Facing::SOUTH)? 1 : 0;
	dz = 1 - dx;
}

// the chest joined to this one, if any
static bool findPair(Level* level, int id, int x, int y, int z, int& px, int& pz)
{
	const int data = level->getData(x, y, z);
	const int facing = data & 7;
	int dx, dz;
	sideAxis(facing, dx, dz);
	// a joined chest looks down the axis, the other half looks up it
	const int dir = (data & JOINED)? -1 : 1;
	px = x + dir * dx; pz = z + dir * dz;
	const int other = (data & JOINED)? facing : (facing | JOINED);
	if (level->getTile(px, y, pz) == id && level->getData(px, y, pz) == other) return true;
	px = x; pz = z;
	return false;
}

// a chest with this facing that is not part of a double chest
static bool isSingle(Level* level, int id, int x, int y, int z, int facing)
{
	int px, pz;
	return level->getTile(x, y, z) == id && level->getData(x, y, z) == facing
		&& !findPair(level, id, x, y, z, px, pz);
}

void ChestTile::setPlacedBy( Level* level, int x, int y, int z, Mob* by )
{
	int facing = 0;
	int dir = (Mth::floor(by->yRot * 4 / (360) + 0.5f)) & 3;

	if (dir == 0) facing = Facing::NORTH;
	if (dir == 1) facing = Facing::EAST;
	if (dir == 2) facing = Facing::SOUTH;
	if (dir == 3) facing = Facing::WEST;

	int dx, dz;
	sideAxis(facing, dx, dz);
	level->setData(x, y, z, facing);

	// join a single chest beside this one that faces the same way
	if (isSingle(level, id, x - dx, y, z - dz, facing))
		level->setData(x, y, z, facing | JOINED);
	else if (level->getTile(x + dx, y, z + dz) == id && level->getData(x + dx, y, z + dz) == facing) {
		level->setData(x + dx, y, z + dz, facing | JOINED);
		int px, pz;
		// it was already the lower half of another pair
		if (findPair(level, id, x + dx + dx, y, z + dz + dz, px, pz) && px == x + dx && pz == z + dz)
			level->setData(x + dx, y, z + dz, facing);
	}

	// the newcomer goes underneath, whichever side it is on
	TileEntity* te = level->getTileEntity(x, y, z);
	if (TileEntity::isType(te, TileEntityType::Chest)) {
		int px, pz;
		const bool joined = findPair(level, id, x, y, z, px, pz);
		((ChestTileEntity*) te)->second = joined;
		if (joined) {
			TileEntity* other = level->getTileEntity(px, y, pz);
			if (TileEntity::isType(other, TileEntityType::Chest))
				((ChestTileEntity*) other)->second = false;
		}
	}
}

void ChestTile::recalcLockDir( Level* level, int x, int y, int z )
{
	// chests keep the facing they were placed with; pairing depends on it
}

int ChestTile::getTexture( LevelSource* level, int x, int y, int z, int face )
{
	if (face == 1) return tex - 1;
	if (face == 0) return tex - 1;

	const int front = level->getData(x, y, z) & 7;

	// LevelSource has no Level*, so match the pair here as findPair() does
	const int data = level->getData(x, y, z);
	int dx, dz;
	sideAxis(front, dx, dz);
	const int dir = (data & JOINED)? -1 : 1;
	const int px = x + dir * dx, pz = z + dir * dz;
	const bool paired = level->getTile(px, y, pz) == id
		&& level->getData(px, y, pz) == (data ^ JOINED);

	if (paired && (dz? (face == 4 || face == 5) : (face == 2 || face == 3))) {
		// front and back are split over two tiles
		int offs = dir < 0? -1 : 0;
		if (face == 3 || face == 4) offs = -1 - offs;
		return (face == front? tex + 16 : tex + 32) + offs;
	}
	if (paired) return tex;
	return (face == front)? tex + 1 : tex;
}

int ChestTile::getTexture( int face )
{
	if (face == 1) return tex - 1;
	if (face == 0) return tex - 1;
	if (face == 3) return tex + 1;
	return tex;
}

bool ChestTile::mayPlace( Level* level, int x, int y, int z, unsigned char face )
{
	return true;
}

void ChestTile::neighborChanged( Level* level, int x, int y, int z, int type )
{
	super::neighborChanged(level, x, y, z, type);
	recalcLockDir(level, x, y, z);
	TileEntity* te = level->getTileEntity(x, y, z);
	if (te != NULL) te->clearCache();
}

void ChestTile::onRemove( Level* level, int x, int y, int z )
{
	if (!level->isClientSide) {
		TileEntity* te = level->getTileEntity(x, y, z);
		if (te != NULL && te->type == TileEntityType::Chest) {
			((ChestTileEntity*) te)->pair = NULL;	// only this half drops
			Container* container = (ChestTileEntity*) te;
			for (int i = 0; i < container->getContainerSize(); i++) {
				ItemInstance* item = container->getItem(i);
				if (item != NULL) {
					float xo = random.nextFloat() * 0.8f + 0.1f;
					float yo = random.nextFloat() * 0.8f + 0.1f;
					float zo = random.nextFloat() * 0.8f + 0.1f;

					while (item->count > 0) {
						int count = random.nextInt(21) + 10;
						if (count > item->count) count = item->count;
						item->count -= count;
						ItemEntity* itemEntity = new ItemEntity(level, x + xo, y + yo, z + zo, ItemInstance(item->id, count, item->getAuxValue()));
						float pow = 0.05f;
						itemEntity->xd = (float) random.nextGaussian() * pow;
						itemEntity->yd = (float) random.nextGaussian() * pow + 0.2f;
						itemEntity->zd = (float) random.nextGaussian() * pow;
						//if (item->hasTag()) {
						//    itemEntity->item->setTag((CompoundTag*) item->getTag()->copy());
						//}
						level->addEntity(itemEntity);
					}
				}
			}
		}
	}
	int px, pz;
	if (findPair(level, id, x, y, z, px, pz)) {
		TileEntity* other = level->getTileEntity(px, y, pz);
		if (TileEntity::isType(other, TileEntityType::Chest))
			((ChestTileEntity*) other)->pair = NULL;
	}
	super::onRemove(level, x, y, z);
}

bool ChestTile::use( Level* level, int x, int y, int z, Player* player )
{
	TileEntity* te = level->getTileEntity(x, y, z);
	if (!TileEntity::isType(te, TileEntityType::Chest))
		return true;

	ChestTileEntity* chest = (ChestTileEntity*) te;

	if (level->isSolidBlockingTile(x, y + 1, z)) return true;

	chest->pair = NULL;
	int px, pz;
	if (findPair(level, id, x, y, z, px, pz)) {
		if (level->isSolidBlockingTile(px, y + 1, pz)) return true;
		TileEntity* other = level->getTileEntity(px, y, pz);
		if (TileEntity::isType(other, TileEntityType::Chest)) {
			// the older chest is listed first
			if (chest->second) {
				chest->pair = NULL;
				ChestTileEntity* lower = (ChestTileEntity*) other;
				lower->pair = chest;
				chest = lower;
			} else {
				chest->pair = (ChestTileEntity*) other;
			}
		}
	}

	if (level->isClientSide) {
		return true;
	}

	player->openContainer(chest);

	return true;
}

TileEntity* ChestTile::newTileEntity()
{
	return TileEntityFactory::createTileEntity(TileEntityType::Chest);
}

bool ChestTile::isFullChest( Level* level, int x, int y, int z )
{
	return false; //@fullchest
	/*
	if (level->getTile(x, y, z) != id) return false;
	if (level->getTile(x - 1, y, z) == id) return true;
	if (level->getTile(x + 1, y, z) == id) return true;
	if (level->getTile(x, y, z - 1) == id) return true;
	if (level->getTile(x, y, z + 1) == id) return true;
	return false;
	*/
}
