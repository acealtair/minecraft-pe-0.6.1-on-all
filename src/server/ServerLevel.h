#ifndef NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__
#define NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__

#include "../world/level/Level.h"

class ServerLevel: public Level
{
	typedef Level super;
public:
	ServerLevel(LevelStorage* levelStorage, const std::string& levelName, const LevelSettings& settings, int generatorVersion, Dimension* fixedDimension = NULL);

	void updateSleepingPlayerList();
	void awakenAllPlayers();
	bool allPlayersSleeping();
	void tick();
protected:
	bool allPlayersAreSleeping;
private:
	// delayed updates are not saved, so torches are woken once after loading
	void resumeRedstone();
	bool redstoneResumed;
};

#endif /* NET_MINECRAFT_WORLD_LEVEL__ServerLevel_H__ */
