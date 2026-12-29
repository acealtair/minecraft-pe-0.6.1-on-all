#include "BorderRenderer.h"
#include "Tesselator.h"
#include "LevelRenderer.h"
#include "../../world/level/FoliageColor.h"
#include "../../util/Random.h"
#include "../../world/level/Level.h"
#include "../../world/level/LevelConstants.h"
#include "../../world/level/GrassColor.h"
#include "../../world/level/biome/Biome.h"
#include "../../world/level/biome/BiomeSource.h"
#include "../../world/level/dimension/Dimension.h"
#include "../../world/level/levelgen/RandomLevelSource.h"
#include "../../world/level/storage/LevelData.h"
#include "../../world/level/tile/Tile.h"
#include "../../world/level/material/Material.h"

static const int GLASS_REACH = 8;	// how close before the wall shows
static const int DEPTH_BELOW = 48;	// deepest cliff face drawn
static const int LEAF_TEX = 53;		// the solid leaf tiles
static const int SPRUCE_TEX = 53 + 5 * 16;
static const int SNOWY_GRASS_TEX = 4 * 16 + 4;
static const int SEA = -999;	// the mesh that is not tied to a chunk
static const float WATER_DROP = 1.0f / 9.0f;	// real water sits this far down

BorderRenderer::BorderRenderer()
:	_level(NULL), _seed(0), _width(0), _darken(-1), _chunksWide(0)
{
}

void BorderRenderer::generate( Level* level ) {
	const int inner = LevelConstants::CHUNK_CACHE_WIDTH;
	_chunksWide = inner + 2;
	_chunkIndex.assign(_chunksWide * _chunksWide, -1);
	_blocks.assign((size_t)(4 * inner + 4) * 32768, 0);
	for (size_t i = 0; i < _meshes.size(); ++i)
	{
		glDeleteBuffers(1, &_meshes[i].vbo);
		glDeleteBuffers(1, &_meshes[i].waterVbo);
	}
	_meshes.clear();

	RandomLevelSource source(level, level->getSeed(), level->getLevelData()->getGeneratorVersion(), false);
	source.options = level->getLevelData()->worldOptions;

	int n = 0;
	for (int cx = -1; cx <= inner; ++cx)
	for (int cz = -1; cz <= inner; ++cz) {
		if (cx >= 0 && cx < inner && cz >= 0 && cz < inner) continue;
		unsigned char* blocks = &_blocks[(size_t)n * 32768];
		Biome** biomes = level->getBiomeSource()->getBiomeBlock(cx * 16, cz * 16, 16, 16);
		float* temperatures = level->getBiomeSource()->temperatures;
		if (source.options.flat) {
			source.prepareFlat(blocks, biomes);
		} else {
			source.prepareHeights(cx, cz, blocks, 0, temperatures);
			source.buildSurfaces(cx, cz, blocks, biomes);
			if (!source.options.noCaves) source.caveFeature.apply(&source, level, cx, cz, blocks, 32768);
			if (!source.options.noRavines) source.canyonFeature.apply(&source, level, cx, cz, blocks, 32768);
		}
		decorate(level, blocks, cx, cz, biomes);
		_chunkIndex[(cx + 1) * _chunksWide + cz + 1] = n++;

		if (_style != 0) continue;	// only the plain sea, or nothing
		Mesh mesh = { cx, cz, 0, 0, 0, 0 };
		glGenBuffers2(1, &mesh.vbo);
		glGenBuffers2(1, &mesh.waterVbo);
		_meshes.push_back(mesh);
	}
	if (_style == 1) {
		Mesh sea = { SEA, SEA, 0, 0, 0, 0 };
		glGenBuffers2(1, &sea.vbo);
		glGenBuffers2(1, &sea.waterVbo);
		_meshes.push_back(sea);
	}
}

// Scenery trees and plants. They stay two blocks inside their ring chunk, so
// no canopy ever reaches into the world where only part of it could be cut.
void BorderRenderer::decorate( Level* level, unsigned char* blocks, int cx, int cz, Biome** biomes ) {
	const WorldOptions& options = level->getLevelData()->worldOptions;
	Random random((long)level->getSeed() + cx * 341873128l + cz * 132897987l);

	Biome* biome = biomes[8 * 16 + 8];
	int trees = 1;
	if (biome == Biome::forest || biome == Biome::rainForest || biome == Biome::taiga) trees = 7;
	if (biome == Biome::desert || biome == Biome::tundra) trees = 0;
	if (options.noTrees) trees = 0;

	for (int i = 0; i < trees; ++i) {
		const int x = 2 + random.nextInt(12), z = 2 + random.nextInt(12);
		unsigned char* column = blocks + ((x * 16 + z) << 7);
		int y = 110;
		while (y > 1 && column[y] == 0) --y;
		if (column[y] != Tile::grass->id) continue;

		const int height = 4 + random.nextInt(3);
		for (int ly = y + height - 2; ly <= y + height + 1; ++ly) {
			const int r = ly > y + height - 1 ? 1 : 2;
			for (int ox = -r; ox <= r; ++ox)
			for (int oz = -r; oz <= r; ++oz) {
				if ((ox == r || ox == -r) && (oz == r || oz == -r) && random.nextInt(2)) continue;
				unsigned char& block = blocks[(((x + ox) * 16 + z + oz) << 7) + ly];
				if (block == 0) block = (unsigned char) ((Tile*)Tile::leaves)->id;
			}
		}
		for (int ly = y + 1; ly <= y + height; ++ly)
			column[ly] = (unsigned char) Tile::treeTrunk->id;
	}

	// snow where the real generator would lay it, on treetops too
	float* temperatures = level->getBiomeSource()->getTemperatureBlock(NULL, cx * 16, cz * 16, 16, 16);
	for (int i = 0; i < 16 * 16; ++i) {
		unsigned char* column = blocks + (i << 7);
		int y = 126;
		while (y > 0 && column[y] == 0) --y;
		const int id = column[y];
		if (id == 0 || id == Tile::ice->id || id == Tile::calmWater->id || id == Tile::water->id
			|| id == Tile::calmLava->id || id == Tile::lava->id) continue;
		if (temperatures[i] - (y - 64) / 64.0f * 0.3f >= 0.5f) continue;
		column[y + 1] = (unsigned char) Tile::topSnow->id;

		// and on the ground under a canopy
		if (id != ((Tile*)Tile::leaves)->id) continue;
		while (y > 0 && (column[y] == 0 || column[y] == ((Tile*)Tile::leaves)->id)) --y;
		if (column[y] == Tile::grass->id || column[y] == Tile::dirt->id || column[y] == Tile::rock->id)
			column[y + 1] = (unsigned char) Tile::topSnow->id;
	}

	if (options.noVegetation) return;
	for (int i = 0; i < 24; ++i) {
		unsigned char* column = blocks + ((random.nextInt(16) * 16 + random.nextInt(16)) << 7);
		int y = 110;
		while (y > 1 && column[y] == 0) --y;
		if (column[y] != Tile::grass->id) continue;
		column[y + 1] = (unsigned char) (i < 21 ? ((Tile*)Tile::tallgrass)->id : ((Tile*)Tile::flower)->id);
	}
}

// ring blocks come from our own copy, -1 is inside the world or past the rim
int BorderRenderer::blockAt( Level* level, int x, int y, int z ) const {
	if (x >= 0 && x < _width && z >= 0 && z < _width) return -1;
	if (x < -16 || z < -16 || x >= _width + 16 || z >= _width + 16) return -1;
	const int index = _chunkIndex[((x + 16) >> 4) * _chunksWide + ((z + 16) >> 4)];
	return _blocks[(size_t)index * 32768 + (((x & 15) * 16 + (z & 15)) << 7) + y];
}

// vertices fade out over the outer half of the ring
static void quad(Tesselator& t, int tex, const float (&p)[4][3], int rgb, float light, float width) {
	const float u0 = (tex & 15) / 16.0f, v0 = (tex >> 4) / 16.0f;
	const float u1 = u0 + 0.0624f, v1 = v0 + 0.0624f;
	const float uv[4][2] = { {u0, v0}, {u0, v1}, {u1, v1}, {u1, v0} };
	for (int i = 0; i < 4; ++i) {
		const float x = p[i][0], z = p[i][2];
		const float out = Mth::Max(Mth::Max(-x, x - width), Mth::Max(-z, z - width));
		const float alpha = Mth::clamp((16.0f - out) / 8.0f, 0.0f, 1.0f);
		t.color((int)(((rgb >> 16) & 0xff) * light), (int)(((rgb >> 8) & 0xff) * light),
			(int)((rgb & 0xff) * light), (int)(alpha * 255));
		t.vertexUV(x, p[i][1], z, uv[i][0], uv[i][1]);
	}
}

static const int DX[] = { -1, 1, 0, 0 }, DZ[] = { 0, 0, -1, 1 };

// real water takes 3 light levels off per block, so match that out here
float BorderRenderer::lightUnder( Level* level, int x, int y, int z, float light ) const {
	int depth = 0;
	while (y + depth < 127 && blockAt(level, x, y + depth, z) == Tile::calmWater->id) ++depth;
	if (depth == 0) return light;
	return level->dimension->brightnessRamp[Mth::clamp(15 - level->skyDarken - 3 * depth, 0, 15)];
}

void BorderRenderer::buildColumn( Level* level, int x, int z, float light, bool waterPass ) {
	Tesselator& t = Tesselator::instance;
	const float fx = (float)x, fz = (float)z, width = (float)_width;
	const int leaves = ((Tile*)Tile::leaves)->id;
	const int water = Tile::calmWater->id;
	const int tallgrass = ((Tile*)Tile::tallgrass)->id, flower = ((Tile*)Tile::flower)->id;

	level->getBiomeSource()->getBiomeBlock(x, z, 1, 1);
	const float temperature = level->getBiomeSource()->temperatures[0];
	const float downfall = level->getBiomeSource()->downfalls[0];
	const bool spruce = temperature < 0.5f;
	const int snow = Tile::topSnow->id;

	int top = 126;
	while (top > 0 && blockAt(level, x, top, z) <= 0) --top;
	int ground = top;
	while (ground > 0) {
		const int id = blockAt(level, x, ground, z);
		if (id != 0 && id != water && id != leaves && id != tallgrass && id != flower && id != snow) break;
		--ground;
	}

	for (int y = top; y > 0 && y > ground - DEPTH_BELOW; --y) {
		const int id = blockAt(level, x, y, z);
		if (id <= 0 || !Tile::tiles[id]) continue;
		const float y0 = (float)y;
		float y1 = y + 1.0f;
		if (waterPass != (id == water)) continue;
		if (id == snow) y1 = y + 0.125f;

		if (id == tallgrass || id == flower) {
			const int tint = id == tallgrass ? GrassColor::get(temperature, downfall) : 0xffffff;
			const int tex = Tile::tiles[id]->getTexture(0, id == tallgrass ? 1 : 0);
			const float a[4][3] = { {fx, y1, fz}, {fx, y0, fz}, {fx + 1, y0, fz + 1}, {fx + 1, y1, fz + 1} };
			const float b[4][3] = { {fx, y1, fz + 1}, {fx, y0, fz + 1}, {fx + 1, y0, fz}, {fx + 1, y1, fz} };
			quad(t, tex, a, tint, light, width);
			quad(t, tex, b, tint, light, width);
			continue;
		}

		int tint = 0xffffff;
		if (id == leaves) tint = spruce ? FoliageColor::getEvergreenColor() : FoliageColor::get(temperature, downfall);
		const int above = blockAt(level, x, y + 1, z);
		if (id == water && above != water) y1 -= WATER_DROP;
		const bool open = above == 0 || above == tallgrass || above == flower || (above == water && id != water);

		if (open) {
			const int upTint = id == Tile::grass->id ? GrassColor::get(temperature, downfall) : tint;
			const int tex = id == leaves ? (spruce ? SPRUCE_TEX : LEAF_TEX) : Tile::tiles[id]->getTexture(1, 0);
			const float up[4][3] = { {fx, y1, fz}, {fx, y1, fz + 1}, {fx + 1, y1, fz + 1}, {fx + 1, y1, fz} };
			quad(t, tex, up, upTint, lightUnder(level, x, y + 1, z, light), width);
		}
		if (id == water) continue;

		const int below = blockAt(level, x, y - 1, z);
		// a snow layer below is only an eighth high, so it hides nothing
		if (below == 0 || below == water || below == tallgrass || below == flower || below == snow) {
			const int tex = id == leaves ? (spruce ? SPRUCE_TEX : LEAF_TEX) : Tile::tiles[id]->getTexture(0, 0);
			const float down[4][3] = { {fx, y0, fz}, {fx + 1, y0, fz}, {fx + 1, y0, fz + 1}, {fx, y0, fz + 1} };
			quad(t, tex, down, tint, light * 0.5f, width);
		}

		for (int face = 0; face < 4; ++face) {
			const int other = blockAt(level, x + DX[face], y, z + DZ[face]);
			if (other != 0 && other != water && other != tallgrass && other != flower && other != snow) continue;
			const float ex = fx + (face == 1 ? 1 : 0), ez = fz + (face == 3 ? 1 : 0);
			const float ax = face < 2 ? 0 : 1, az = face < 2 ? 1 : 0;
			const float side[4][3] = { {ex, y1, ez}, {ex, y0, ez}, {ex + ax, y0, ez + az}, {ex + ax, y1, ez + az} };
			const int tex = id == leaves ? (spruce ? SPRUCE_TEX : LEAF_TEX) : (id == Tile::grass->id && above == snow) ? SNOWY_GRASS_TEX : Tile::tiles[id]->getTexture(2 + face, 0);
			quad(t, tex, side, tint, lightUnder(level, x + DX[face], y, z + DZ[face], light) * (face < 2 ? 0.6f : 0.8f), width);
		}
	}

	// Columns on the edge get a full face towards the world, so digging or
	// looking through water or caves there never shows an empty gap.
	if (waterPass) return;
	for (int face = 0; face < 4; ++face) {
		const int nx = x + DX[face], nz = z + DZ[face];
		if (nx < 0 || nx >= _width || nz < 0 || nz >= _width) continue;
		const float ex = fx + (face == 1 ? 1 : 0), ez = fz + (face == 3 ? 1 : 0);
		const float ax = face < 2 ? 0 : 1, az = face < 2 ? 1 : 0;
		// one past the ground, for the thin edge of a snow layer
		for (int y = 0; y <= ground + 1; ++y) {
			const int id = blockAt(level, x, y, z);
			if (y > ground && id != Tile::topSnow->id) break;
			const float height = id == Tile::topSnow->id ? 0.125f : 1.0f;
			if (id <= 0 || id == water || !Tile::tiles[id]) continue;
			const float side[4][3] = { {ex, y + height, ez}, {ex, (float)y, ez},
				{ex + ax, (float)y, ez + az}, {ex + ax, y + height, ez + az} };
			const int tex = (id == Tile::grass->id && blockAt(level, x, y + 1, z) == Tile::topSnow->id)
				? SNOWY_GRASS_TEX : Tile::tiles[id]->getTexture(2 + face, 0);
			const float depth = Mth::clamp(1.0f - (ground - y) * 0.08f, 0.25f, 1.0f);
			quad(t, tex, side, 0xffffff, light * depth * 0.7f, width);
		}
	}
}

void BorderRenderer::build( Level* level ) {
	const float light = level->dimension->brightnessRamp[Mth::clamp(15 - level->skyDarken, 0, 15)];
	Tesselator& t = Tesselator::instance;
	for (size_t i = 0; i < _meshes.size(); ++i) {
		Mesh& mesh = _meshes[i];
		if (mesh.cx == SEA) {
			buildSea(level, light, mesh);
			continue;
		}
		for (int pass = 0; pass < 2; ++pass) {
			const bool water = pass == 1;
			t.begin();
			for (int x = mesh.cx * 16; x < mesh.cx * 16 + 16; ++x)
			for (int z = mesh.cz * 16; z < mesh.cz * 16 + 16; ++z)
				buildColumn(level, x, z, light, water);
			RenderChunk chunk = t.end(true, water ? mesh.waterVbo : mesh.vbo);
			(water ? mesh.waterCount : mesh.count) = chunk.vertexCount;
		}
	}
}

// "Beta": one flat sea to the horizon over a gravel bed, in 2x2 tiles
void BorderRenderer::buildSea( Level* level, float light, Mesh& mesh ) {
	static const int REACH = 64, STEP = 2;
	const float bedLight = level->dimension->brightnessRamp[Mth::clamp(15 - level->skyDarken - 8, 0, 15)];
	Tesselator& t = Tesselator::instance;
	for (int pass = 0; pass < 2; ++pass) {
		const bool water = pass == 1;
		const int tex = water ? Tile::calmWater->getTexture(1, 0) : Tile::gravel->getTexture(1, 0);
		const float y = water ? 64.0f - WATER_DROP : 56.0f;
		const float u0 = (tex & 15) / 16.0f, v0 = (tex >> 4) / 16.0f;
		const float u1 = u0 + 0.0624f, v1 = v0 + 0.0624f;
		const int grey = (int)(255 * (water ? light : bedLight));
		t.begin();
		for (int x = -REACH; x < _width + REACH; x += STEP)
		for (int z = -REACH; z < _width + REACH; z += STEP) {
			if (x >= 0 && x < _width && z >= 0 && z < _width) continue;
			const float p[4][2] = { {(float)x, (float)z}, {(float)x, (float)(z + STEP)},
				{(float)(x + STEP), (float)(z + STEP)}, {(float)(x + STEP), (float)z} };
			const float uv[4][2] = { {u0, v0}, {u0, v1}, {u1, v1}, {u1, v0} };
			for (int i = 0; i < 4; ++i) {
				const float out = Mth::Max(Mth::Max(-p[i][0], p[i][0] - _width), Mth::Max(-p[i][1], p[i][1] - _width));
				const float alpha = Mth::clamp((REACH - out) / 24.0f, 0.0f, 1.0f);
				t.color(grey, grey, grey, (int)(255 * alpha));
				t.vertexUV(p[i][0], y, p[i][1], uv[i][0], uv[i][1]);
			}
		}
		RenderChunk chunk = t.end(true, water ? mesh.waterVbo : mesh.vbo);
		(water ? mesh.waterCount : mesh.count) = chunk.vertexCount;
	}
}

void BorderRenderer::render( Level* level, LevelRenderer* renderer, float camX, float camY, float camZ, int style ) {
	if (!level || level->dimension == NULL) return;
	if (level != _level || level->getSeed() != _seed || LevelConstants::LEVEL_WIDTH != _width || style != _style) {
		_style = style;
		_level = level;
		_seed = level->getSeed();
		_width = LevelConstants::LEVEL_WIDTH;
		_darken = -1;
		generate(level);
	}
	if (_darken != level->skyDarken) {
		_darken = level->skyDarken;
		build(level);
	}

	// only next to terrain that is already on screen, never ahead of it
	const int inner = _width / 16;
	std::vector<bool> shown = renderer->shownColumns(inner);

	glDisable2(GL_CULL_FACE);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthFunc(GL_LEQUAL);
	glPushMatrix2();
	glTranslatef2(-camX, -camY, -camZ);
	// depth first, so each pixel of the fading part is blended only once;
	// then the same again for the water, over what is under it
	for (int pass = 0; pass < 4; ++pass) {
		const bool water = pass >= 2;
		const GLboolean colour = (pass & 1) ? GL_TRUE : GL_FALSE;
		glColorMask(colour, colour, colour, colour);
		for (size_t i = 0; i < _meshes.size(); ++i) {
			const Mesh& mesh = _meshes[i];
			const int ix = Mth::clamp(mesh.cx, 0, inner - 1), iz = Mth::clamp(mesh.cz, 0, inner - 1);
			const int count = water ? mesh.waterCount : mesh.count;
			if (count > 0 && (mesh.cx == SEA || shown[ix * inner + iz]))
				drawArrayVTC(water ? mesh.waterVbo : mesh.vbo, count, VertexSizeBytes);
		}
	}
	glPopMatrix2();

	renderGlass(level, camX, camY, camZ);
	glDisable2(GL_BLEND);
	glEnable2(GL_CULL_FACE);
}

// only the patch of wall around the player, at any height
void BorderRenderer::renderGlass( Level* level, float camX, float camY, float camZ ) {
	const float light = level->dimension->brightnessRamp[Mth::clamp(15 - level->skyDarken, 0, 15)];
	const int glass = Tile::glass->getTexture(2, 0);
	const float u0 = (glass & 15) / 16.0f, v0 = (glass >> 4) / 16.0f;
	const int grey = (int)(255 * light);
	Tesselator& t = Tesselator::instance;

	bool any = false;
	for (int side = 0; side < 4; ++side) {
		const float edge = (side & 1) ? _width - 0.02f : 0.02f;
		const float across = side < 2 ? camX - edge : camZ - edge;
		const float along = side < 2 ? camZ : camX;
		if (Mth::abs(across) >= GLASS_REACH) continue;

		for (int i = (int)along - GLASS_REACH; i <= (int)along + GLASS_REACH; ++i) {
			if (i < 0 || i >= _width) continue;
			for (int y = (int)camY - GLASS_REACH; y <= (int)camY + GLASS_REACH; ++y) {
				const float da = i + 0.5f - along, dy = y + 0.5f - camY;
				const float dist = Mth::sqrt(across * across + da * da + dy * dy);
				const int alpha = (int)(255 * Mth::clamp((GLASS_REACH - dist) / 4.0f, 0.0f, 1.0f));
				if (alpha == 0) continue;
				if (!any) {
					t.begin();
					any = true;
				}
				t.color(grey, grey, grey, alpha);
				for (int k = 0; k < 4; ++k) {
					const float a = i + (k >= 2 ? 1.0f : 0.0f);
					const float h = y + (k == 0 || k == 3 ? 1.0f : 0.0f);
					const float u = u0 + (k >= 2 ? 0.0624f : 0), v = v0 + (k == 1 || k == 2 ? 0.0624f : 0);
					if (side < 2) t.vertexUV(edge - camX, h - camY, a - camZ, u, v);
					else t.vertexUV(a - camX, h - camY, edge - camZ, u, v);
				}
			}
		}
	}
	if (any) t.draw();
}
