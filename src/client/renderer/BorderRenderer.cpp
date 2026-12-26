#include "BorderRenderer.h"
#include "Tesselator.h"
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

static const int WALL_Y0 = 40;
static const int WALL_ABOVE = 5;	// glass rows above the ground
static const int MAX_DROP = 24;	// deepest cliff face drawn

BorderRenderer::BorderRenderer()
:	_level(NULL), _seed(0), _width(0), _darken(-1), _chunksWide(0), _hasBuffers(false)
{
	for (int i = 0; i < SIDES; ++i) _count[i] = 0;
}

void BorderRenderer::generate( Level* level ) {
	const int inner = LevelConstants::CHUNK_CACHE_WIDTH;
	_chunksWide = inner + 2;
	_chunkIndex.assign(_chunksWide * _chunksWide, -1);
	_blocks.assign((size_t)(4 * inner + 4) * 32768, 0);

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
		}
		_chunkIndex[(cx + 1) * _chunksWide + cz + 1] = n++;
	}
}

// ring blocks come from our own copy, blocks inside the world from the level
int BorderRenderer::blockAt( Level* level, int x, int y, int z ) const {
	if (x >= 0 && x < _width && z >= 0 && z < _width) return level->getTile(x, y, z);
	if (x < -16 || z < -16 || x >= _width + 16 || z >= _width + 16) return -1;
	const int index = _chunkIndex[((x + 16) >> 4) * _chunksWide + ((z + 16) >> 4)];
	return _blocks[(size_t)index * 32768 + (((x & 15) * 16 + (z & 15)) << 7) + y];
}

static void quad(Tesselator& t, int tex, const float (&p)[4][3]) {
	const float u0 = (tex & 15) / 16.0f, v0 = (tex >> 4) / 16.0f;
	const float u1 = u0 + 0.0624f, v1 = v0 + 0.0624f;
	t.vertexUV(p[0][0], p[0][1], p[0][2], u0, v0);
	t.vertexUV(p[1][0], p[1][1], p[1][2], u0, v1);
	t.vertexUV(p[2][0], p[2][1], p[2][2], u1, v1);
	t.vertexUV(p[3][0], p[3][1], p[3][2], u1, v0);
}

static void shade(Tesselator& t, int rgb, float light) {
	t.color((int)(((rgb >> 16) & 0xff) * light), (int)(((rgb >> 8) & 0xff) * light), (int)((rgb & 0xff) * light), 255);
}

void BorderRenderer::build( Level* level ) {
	if (!_hasBuffers) {
		glGenBuffers2(SIDES, _vbo);
		_hasBuffers = true;
	}
	const float light = level->dimension->brightnessRamp[Mth::clamp(15 - level->skyDarken, 0, 15)];
	const int w = _width;
	const int x0s[] = { -16, w, 0, 0 },     x1s[] = { 0, w + 16, w, w };
	const int z0s[] = { -16, -16, -16, w }, z1s[] = { w + 16, w + 16, 0, w + 16 };
	static const int dx[] = { -1, 1, 0, 0 }, dz[] = { 0, 0, -1, 1 };
	Tesselator& t = Tesselator::instance;

	for (int side = 0; side < 4; ++side) {
		t.begin();
		for (int x = x0s[side]; x < x1s[side]; ++x)
		for (int z = z0s[side]; z < z1s[side]; ++z) {
			int y = 127;
			while (y > 0 && blockAt(level, x, y, z) <= 0) --y;
			const int id = blockAt(level, x, y, z);
			Tile* tile = id > 0 ? Tile::tiles[id] : NULL;
			if (!tile) continue;

			const float fx = (float)x, fz = (float)z, top = y + 1.0f;
			int tint = 0xffffff;
			if (tile == (Tile*)Tile::grass) {
				level->getBiomeSource()->getBiomeBlock(x, z, 1, 1);
				tint = GrassColor::get(level->getBiomeSource()->temperatures[0], level->getBiomeSource()->downfalls[0]);
			}
			// opaque here, so dim water to match the see-through kind
			shade(t, tint, tile->material == Material::water ? light * 0.75f : light);
			const float up[4][3] = { {fx, top, fz}, {fx, top, fz + 1}, {fx + 1, top, fz + 1}, {fx + 1, top, fz} };
			quad(t, tile->getTexture(1, 0), up);

			for (int face = 0; face < 4; ++face) {
				const int nx = x + dx[face], nz = z + dz[face];
				if (blockAt(level, nx, 0, nz) < 0) continue;	// outer rim
				for (int by = y; by > 0 && by > y - MAX_DROP; --by) {
					if (blockAt(level, nx, by, nz) > 0) break;
					const int bid = blockAt(level, x, by, z);
					if (bid <= 0 || !Tile::tiles[bid]) continue;
					const float ex = fx + (face == 1 ? 1 : 0), ez = fz + (face == 3 ? 1 : 0);
					const float ax = face < 2 ? 0 : 1, az = face < 2 ? 1 : 0;
					const float side4[4][3] = { {ex, by + 1.0f, ez}, {ex, (float)by, ez},
						{ex + ax, (float)by, ez + az}, {ex + ax, by + 1.0f, ez + az} };
					shade(t, 0xffffff, light * (face < 2 ? 0.6f : 0.8f));
					quad(t, Tile::tiles[bid]->getTexture(2 + face, 0), side4);
				}
			}
		}
		RenderChunk chunk = t.end(true, _vbo[side]);
		_count[side] = chunk.vertexCount;
	}

	// glass along the four edges
	const int glass = Tile::glass->getTexture(2, 0);
	for (int side = 0; side < 4; ++side) {
		t.begin();
		shade(t, 0xffffff, light);
		const float edge = (side & 1) ? w - 0.01f : 0.01f;
		for (int i = 0; i < w; ++i) {
		// follow the ground just outside the edge
		const int ox = side < 2 ? (side ? w : -1) : i;
		const int oz = side < 2 ? i : (side == 3 ? w : -1);
		int ground = 127;
		while (ground > WALL_Y0 && blockAt(level, ox, ground, oz) <= 0) --ground;
		for (int y = WALL_Y0; y < ground + 1 + WALL_ABOVE; ++y) {
			const float a = (float)i, b = i + 1.0f, lo = (float)y, hi = y + 1.0f;
			if (side < 2) {
				const float p[4][3] = { {edge, hi, a}, {edge, lo, a}, {edge, lo, b}, {edge, hi, b} };
				quad(t, glass, p);
			} else {
				const float p[4][3] = { {a, hi, edge}, {a, lo, edge}, {b, lo, edge}, {b, hi, edge} };
				quad(t, glass, p);
			}
		}
		}
		RenderChunk chunk = t.end(true, _vbo[4 + side]);
		_count[4 + side] = chunk.vertexCount;
	}
}

void BorderRenderer::render( Level* level, float camX, float camY, float camZ ) {
	if (!level || level->dimension == NULL) return;
	if (level != _level || level->getSeed() != _seed || LevelConstants::LEVEL_WIDTH != _width) {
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

	glDisable2(GL_CULL_FACE);
	glPushMatrix2();
	glTranslatef2(-camX, -camY, -camZ);
	for (int i = 0; i < SIDES; ++i)
		if (_count[i] > 0) drawArrayVTC(_vbo[i], _count[i], VertexSizeBytes);
	glPopMatrix2();
	glEnable2(GL_CULL_FACE);
}

void BorderRenderer::renderFog( Level* level, float camX, float camY, float camZ, float a ) {
	if (level != _level) return;
	const Vec3 fog = level->getFogColor(a);
	const float w = (float)_width;
	Tesselator& t = Tesselator::instance;

	glDisable2(GL_TEXTURE_2D);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	// layers from the outside in, so they blend back to front
	for (int d = 16; d >= 8; d -= 2) {
		const float lo = (float)-d, hi = w + d, y0 = -camY, y1 = 100 - camY;
		const float x0 = lo - camX, x1 = hi - camX, z0 = lo - camZ, z1 = hi - camZ;
		t.begin();
		t.color((float)fog.x, (float)fog.y, (float)fog.z, d == 16 ? 1.0f : 0.35f);
		t.vertex(x0, y0, z0); t.vertex(x0, y1, z0); t.vertex(x0, y1, z1); t.vertex(x0, y0, z1);
		t.vertex(x1, y0, z0); t.vertex(x1, y1, z0); t.vertex(x1, y1, z1); t.vertex(x1, y0, z1);
		t.vertex(x0, y0, z0); t.vertex(x0, y1, z0); t.vertex(x1, y1, z0); t.vertex(x1, y0, z0);
		t.vertex(x0, y0, z1); t.vertex(x0, y1, z1); t.vertex(x1, y1, z1); t.vertex(x1, y0, z1);
		t.draw();
	}
	glEnable2(GL_TEXTURE_2D);
}
