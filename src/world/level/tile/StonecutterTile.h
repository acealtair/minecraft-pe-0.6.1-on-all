#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__StonecutterTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__StonecutterTile_H__

#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../entity/player/Player.h"
#include "../../../util/Mth.h"

class StonecutterTile: public Tile
{
	typedef Tile super;
public:
    StonecutterTile(int id)
	:	super(id, Material::stone)
	{
        tex = 13 + 16 * 2;
    }

    int getTexture(int face) {
		return getTexture(face, Facing::SOUTH);
    }

	// data is the side the saw faces; older worlds have 0 there
	int getTexture(int face, int data) {
		if (face == Facing::UP) return 9 + 10 * 16;
		if (face == Facing::DOWN) return 14 + 3 * 16;
		const int front = data >= Facing::NORTH && data <= Facing::EAST? data : Facing::SOUTH;
		return face == front? 8 + 10 * 16 : tex;
	}

	int getTexture(LevelSource* level, int x, int y, int z, int face) {
		return getTexture(face, level->getData(x, y, z));
	}

	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) {
		const int facing[] = { Facing::NORTH, Facing::EAST, Facing::SOUTH, Facing::WEST };
		level->setData(x, y, z, facing[(Mth::floor(by->yRot * 4 / 360 + 0.5f)) & 3]);
	}

	bool use(Level* level, int x, int y, int z, Player* player) {
		player->startStonecutting(x, y, z);
        return true;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__StonecutterTile_H__*/
