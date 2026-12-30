#ifndef NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__
#define NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__

//package net.minecraft.world.level;
#include <string>

namespace GameType {
	const int Undefined = -1;
	const int Survival = 0;
	const int Creative = 1;

	const int Default = Creative;
}

// Chosen on the create screen and saved in level.dat. All defaults mean the
// normal generator.
struct WorldOptions
{
	bool flat = false;
	int biome = 0;	// 0 = all biomes, otherwise see BiomeSource.cpp
	bool noCaves = false;
	bool noRavines = false;
	bool noLakes = false;
	bool noVegetation = false;	// trees, grass, flowers, mushrooms, reeds, cacti
	bool bigTrees = false;
	bool noTrees = false;
	int water = 0;	// 0 = normal, 1 = high, 2 = low, 3 = none
	int ores = 0;	// 0 = normal, 1 = sparse, 2 = generous
	bool noPassive = false;
	bool noHostile = false;
	// World rule: sprint, sneak button, and jump moved to the right side
	bool crouchSprint = true;	// gamerule modernMovement
	bool keepInventory = false;
	bool daylightCycle = true;
	bool weatherCycle = true;
	// current weather, carried here so it is saved with the world
	bool raining = false;
	bool thundering = false;
	int rainTime = 0;		// ticks until the cycle flips it
	int thunderTime = 0;
};

class LevelSettings
{
public:
	WorldOptions world;

    LevelSettings(long seed, int gameType, bool allowCheats = false)
    :   seed(seed),
        gameType(gameType),
        allowCheats(allowCheats)
    {
    }
	static LevelSettings None() {
		return LevelSettings(-1,-1,false);
	}

    long getSeed() const {
        return seed;
    }

    int getGameType() const {
        return gameType;
    }

    bool getAllowCheats() const {
        return allowCheats;
    }

	//
	// Those two should actually not be here
	// @todo: Move out when we add LevelSettings.cpp :p
	//
	static int validateGameType(int gameType) {
        switch (gameType) {
		case GameType::Creative:
		case GameType::Survival:
            return gameType;
        }
        return GameType::Default;
    }

	static std::string gameTypeToString(int gameType) {
		if (gameType == GameType::Survival) return "Survival";
		if (gameType == GameType::Creative) return "Creative";
		return "Undefined";
	}

private:
    const long seed;
    const int gameType;
    const bool allowCheats;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__*/
