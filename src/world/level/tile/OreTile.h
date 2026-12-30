#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__OreTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__OreTile_H__

//package net.minecraft.world.level.tile;

#include "../../../util/Random.h"
#include "../material/Material.h"

#include "Tile.h"
#include "../../item/DyePowderItem.h"

class OreTile: public Tile
{
public:
    OreTile(int id, int tex)
	:	Tile(id, tex, Material::stone)
	{
    }

    int getResource(int data, Random* random) {
        if (id == Tile::coalOre->id) return Item::coal->id;
        if (id == Tile::emeraldOre->id) return Item::emerald->id;
        return id;
    }

    int getResourceCount(Random* random) {
        return 1;
    }

protected:
    //@Override
    int getSpawnResourcesAuxValue(int data) {
        // lapis spawns blue dye
        return 0;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__OreTile_H__*/
