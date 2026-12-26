#ifndef NET_MINECRAFT_CLIENT_RENDERER__BorderRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__BorderRenderer_H__

#include "gles.h"
#include <vector>

class Level;

// Scenery outside the world: one ring of chunks generated from the seed, a
// glass wall on the edge and fog over the far half. It is only drawn, so
// nothing out there can be touched, saved or spawned in.
class BorderRenderer
{
public:
	BorderRenderer();

	// solid parts; call with the camera position, terrain state set up
	void render(Level* level, float camX, float camY, float camZ);
	// call after the water layer
	void renderFog(Level* level, float camX, float camY, float camZ, float a);
private:
	static const int SIDES = 8;	// 4 of terrain, 4 of glass

	void generate(Level* level);
	void build(Level* level);
	int blockAt(Level* level, int x, int y, int z) const;

	Level* _level;
	long _seed;
	int _width, _darken, _chunksWide;
	std::vector<unsigned char> _blocks;	// ring chunks, 32768 bytes each
	std::vector<int> _chunkIndex;		// per chunk of the outer square, -1 inside
	GLuint _vbo[SIDES];
	int _count[SIDES];
	bool _hasBuffers;
};

#endif
