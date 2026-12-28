#ifndef NET_MINECRAFT_CLIENT_RENDERER__BorderRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__BorderRenderer_H__

#include "gles.h"
#include <vector>

class Level;
class Biome;
class LevelRenderer;

// Scenery outside the world: one ring of chunks generated from the seed, a
// fading out with distance, and a glass wall that shows up close. Only drawn, so
// nothing out there can be touched, saved or spawned in.
class BorderRenderer
{
public:
	BorderRenderer();

	// call with the camera position, terrain state set up
	void render(Level* level, LevelRenderer* renderer, float camX, float camY, float camZ, int style);
private:
	struct Mesh {
		int cx, cz;		// ring chunk position
		GLuint vbo;
		int count;
		GLuint waterVbo;	// see-through, drawn after everything solid
		int waterCount;
	};

	void generate(Level* level);
	void decorate(Level* level, unsigned char* blocks, int cx, int cz, Biome** biomes);
	void build(Level* level);
	void buildColumn(Level* level, int x, int z, float light, bool waterPass);
	int _style;
	void buildSea(Level* level, float light, Mesh& mesh);
	float lightUnder(Level* level, int x, int y, int z, float light) const;
	void renderGlass(Level* level, float camX, float camY, float camZ);
	int blockAt(Level* level, int x, int y, int z) const;

	Level* _level;
	long _seed;
	int _width, _darken, _chunksWide;
	std::vector<unsigned char> _blocks;	// ring chunks, 32768 bytes each
	std::vector<int> _chunkIndex;		// per chunk of the outer square, -1 inside
	std::vector<Mesh> _meshes;
};

#endif
