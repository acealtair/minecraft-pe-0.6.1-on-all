#ifndef NET_MINECRAFT_CLIENT_RENDERER__WeatherRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__WeatherRenderer_H__

#include <vector>

class Level;
class Minecraft;

// falling rain and snow around the camera, plus their sounds
class WeatherRenderer
{
public:
	void tick(Minecraft* mc);
	void render(Minecraft* mc, float camX, float camY, float camZ, float a);

private:
	struct Column { int x, z, floor; bool snow; };
	void findColumns(Level* level, int x, int z);
	void renderBolt(Level* level, float camX, float camY, float camZ);

	std::vector<Column> columns;
	Level* lastLevel = nullptr;
	int lastX = 0, lastZ = 0;
	int age = 0, ticks = 0, soundWait = 0, thunderSeen = 0;
};

#endif
