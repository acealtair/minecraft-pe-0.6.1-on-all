#ifndef NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__

#include "world/level/LevelSettings.h"
#include "../Packet.h"
#include "world/level/LevelConstants.h"
#include <cstdint>

class StartGamePacket : public Packet
{
public:
	int32_t levelSeed;
	int levelGeneratorVersion;
	int gameType;

	int entityId;
	float x, y, z;

	int chunkCacheWidth = 0;
	WorldOptions world;	// guests follow the host's world options and rules
	StartGamePacket()
	{
	}

	StartGamePacket(long seed, int levelGeneratorVersion, int gameType, int entityId, float x, float y, float z, int chunkCacheWidth)
	:	levelSeed((int32_t)seed),
		levelGeneratorVersion(levelGeneratorVersion),
		gameType(gameType),
		entityId(entityId),
		x(x),
		y(y),
		z(z),
		chunkCacheWidth(chunkCacheWidth)
	{
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_STARTGAME));

		bitStream->Write(levelSeed);
		bitStream->Write(levelGeneratorVersion);
		bitStream->Write(gameType);
		bitStream->Write(entityId);
		bitStream->Write(x);
		bitStream->Write(y);
		bitStream->Write(z);
		bitStream->Write(LevelConstants::CHUNK_CACHE_WIDTH);
		bitStream->Write(world.biome);
		bitStream->Write(world.water);
		const int flags = world.flat | world.noCaves << 1 | world.noRavines << 2 | world.noLakes << 3
			| world.noVegetation << 4 | world.bigTrees << 5 | world.noTrees << 6
			| world.noPassive << 7 | world.noHostile << 8 | world.crouchSprint << 9 | world.keepInventory << 10;
		bitStream->Write(flags);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(levelSeed);
		bitStream->Read(levelGeneratorVersion);
		bitStream->Read(gameType);
		bitStream->Read(entityId);
		bitStream->Read(x);
		bitStream->Read(y);
		bitStream->Read(z);

		if (bitStream->GetNumberOfUnreadBits() > 0) {
			bitStream->Read(chunkCacheWidth);
		}
		if (bitStream->GetNumberOfUnreadBits() > 0) {
			int flags = 0;
			bitStream->Read(world.biome);
			bitStream->Read(world.water);
			bitStream->Read(flags);
			world.flat = flags & 1;          world.noCaves = flags & 2;
			world.noRavines = flags & 4;     world.noLakes = flags & 8;
			world.noVegetation = flags & 16; world.bigTrees = flags & 32;
			world.noTrees = flags & 64;      world.noPassive = flags & 128;
			world.noHostile = flags & 256;   world.crouchSprint = flags & 512;
			world.keepInventory = flags & 1024;
		}
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (StartGamePacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__*/
