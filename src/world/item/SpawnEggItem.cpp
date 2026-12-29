#include "SpawnEggItem.h"
#include "ItemInstance.h"
#include "../entity/MobFactory.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/MobSpawner.h"

const int SpawnEggItem::MOBS[SpawnEggItem::NUM_MOBS] = {
	MobTypes::Chicken, MobTypes::Cow, MobTypes::Pig, MobTypes::Sheep,
	MobTypes::Zombie, MobTypes::Creeper, MobTypes::Skeleton, MobTypes::Spider,
	MobTypes::PigZombie
};

SpawnEggItem::SpawnEggItem( int id )
:	super(id)
{
	setStackedByData(true);
	setMaxDamage(0);	// the aux value is the mob, not wear
}

int SpawnEggItem::indexOf( int mobType ) {
	for (int i = 0; i < NUM_MOBS; ++i)
		if (MOBS[i] == mobType) return i;
	return 0;
}

// the eggs sit on row 12 of items.png, in the order of MOBS
int SpawnEggItem::getIcon( int auxValue ) {
	return 12 * 16 + indexOf(auxValue);
}

std::string SpawnEggItem::getDescriptionId( const ItemInstance* instance ) const {
	static const char* names[] = { "chicken", "cow", "pig", "sheep",
		"zombie", "creeper", "skeleton", "spider", "pigZombie" };
	return std::string("item.spawnEgg.") + names[indexOf(instance->getAuxValue())];
}

bool SpawnEggItem::useOn( ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ ) {
	if (level->isClientSide) return true;

	static const int step[6][3] = { {0,-1,0}, {0,1,0}, {0,0,-1}, {0,0,1}, {-1,0,0}, {1,0,0} };
	if (face < 0 || face > 5) return false;
	x += step[face][0];
	y += step[face][1];
	z += step[face][2];

	Mob* mob = MobFactory::CreateMob(itemInstance->getAuxValue(), level);
	if (!mob) return false;
	MobSpawner::addMob(level, mob, x + 0.5f, (float) y, z + 0.5f, level->random.nextFloat() * 360, 0, true);
	mob->playAmbientSound();

	if (!player->abilities.instabuild) itemInstance->count--;
	return true;
}
