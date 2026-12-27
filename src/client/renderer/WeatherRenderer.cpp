#include "WeatherRenderer.h"

#include <cmath>
#include <cstdlib>

#include "Tesselator.h"
#include "Textures.h"
#include "gles.h"
#include "../Minecraft.h"
#include "../player/LocalPlayer.h"
#include "../sound/SoundEngine.h"
#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/LevelConstants.h"
#include "../../world/level/biome/Biome.h"
#include "../../world/level/biome/BiomeSource.h"
#include "../../world/level/material/Material.h"

static const int RADIUS = 7;

void WeatherRenderer::findColumns(Level* level, int cx, int cz) {
	columns.clear();
	for (int x = cx - RADIUS; x <= cx + RADIUS; ++x)
		for (int z = cz - RADIUS; z <= cz + RADIUS; ++z) {
			if (x < 0 || z < 0 || x >= LevelConstants::LEVEL_WIDTH || z >= LevelConstants::LEVEL_DEPTH) continue;
			if ((x - cx) * (x - cx) + (z - cz) * (z - cz) > RADIUS * RADIUS) continue;

			Biome** biomes = level->getBiomeSource()->getBiomeBlock(x, z, 1, 1);
			if (biomes[0] == Biome::desert) continue;
			const float temperature = level->getBiomeSource()->temperatures[0];

			int y = 127;
			while (y > 0) {
				const Material* m = level->getMaterial(x, y, z);
				if (m->blocksMotion() || m->isLiquid()) break;
				--y;
			}
			const Column column = { x, z, y + 1, temperature - (y + 1 - 64) / 64.0f * 0.3f < 0.5f };
			columns.push_back(column);
		}
}

void WeatherRenderer::tick(Minecraft* mc) {
	Level* level = mc->level;
	if (!level || !mc->player) return;
	++ticks;

	if (level != lastLevel) {
		columns.clear();
		thunderSeen = level->thunderCount;
	}
	const int x = Mth::floor(mc->player->x), z = Mth::floor(mc->player->z);
	const bool wet = level->getRainLevel(1) > 0;
	// refreshed now and then for blocks placed or broken overhead
	if (wet && (columns.empty() || x != lastX || z != lastZ || ++age >= 10)) {
		findColumns(level, x, z);
		lastX = x; lastZ = z; age = 0;
	}
	lastLevel = level;

	if (level->thunderCount != thunderSeen) {
		thunderSeen = level->thunderCount;
		mc->soundEngine->playUI("weather.thunder", 1.0f, 0.8f + (rand() % 40) / 100.0f);
	}

	if (soundWait > 0) --soundWait;
	if (!wet || soundWait > 0) return;
	for (size_t i = 0; i < columns.size(); ++i) {
		const Column& c = columns[i];
		if (c.x != x || c.z != z || c.snow) continue;
		// muffled under a roof or in a cave
		const float volume = c.floor > mc->player->y ? 0.15f : 0.45f;
		mc->soundEngine->playUI("weather.rain", volume * level->getRainLevel(1), 1.0f);
		soundWait = 32;
	}
}

// a jagged white streak from the clouds to where it struck
void WeatherRenderer::renderBolt(Level* level, float camX, float camY, float camZ) {
	glPushMatrix2();
	glTranslatef2(-camX, -camY, -camZ);
	glDisable2(GL_TEXTURE_2D);
	glDisable2(GL_CULL_FACE);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE);

	Tesselator& t = Tesselator::instance;
	// a soft halo, then the bright core
	for (int layer = 0; layer < 2; ++layer) {
		const float w = layer == 0 ? 0.7f : 0.2f;
		t.begin();
		t.color(0.75f, 0.8f, 1.0f, layer == 0 ? 0.35f : 1.0f);
		unsigned int seed = level->boltX * 341873128u + level->boltZ * 132897987u + 1;
		float x = level->boltX + 0.5f, z = level->boltZ + 0.5f, y = (float) level->boltY;
		while (y < 128) {
			seed = seed * 1103515245u + 12345u;
			const float nx = x + ((int) ((seed >> 8) & 15) - 7.5f) * 0.3f;
			const float nz = z + ((int) ((seed >> 16) & 15) - 7.5f) * 0.3f;
			const float ny = y + 7;
			t.vertex(x - w, y, z); t.vertex(x + w, y, z); t.vertex(nx + w, ny, nz); t.vertex(nx - w, ny, nz);
			t.vertex(x, y, z - w); t.vertex(x, y, z + w); t.vertex(nx, ny, nz + w); t.vertex(nx, ny, nz - w);
			x = nx; y = ny; z = nz;
		}
		t.draw();
	}

	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable2(GL_BLEND);
	glEnable2(GL_CULL_FACE);
	glEnable2(GL_TEXTURE_2D);
	glPopMatrix2();
}

void WeatherRenderer::render(Minecraft* mc, float camX, float camY, float camZ, float a) {
	Level* level = mc->level;
	if (!level || level != lastLevel) return;
	const float rain = level->getRainLevel(a);
	if (level->boltTicks > 0) renderBolt(level, camX, camY, camZ);
	if (rain <= 0 || columns.empty()) return;

	glPushMatrix2();
	glTranslatef2(-camX, -camY, -camZ);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable2(GL_CULL_FACE);
	glDisable2(GL_ALPHA_TEST);
	glDepthMask(GL_FALSE);

	const float time = ticks + a;
	const float light = 1.0f - level->getSkyDarken(a) / 14.0f;

	for (int pass = 0; pass < 2; ++pass) {
		const bool snow = pass == 1;
		mc->textures->loadAndBindTexture(snow ? "environment/snow.png" : "environment/rain.png");
		Tesselator& t = Tesselator::instance;
		t.begin();
		for (size_t i = 0; i < columns.size(); ++i) {
			const Column& c = columns[i];
			if (c.snow != snow) continue;
			float y0 = camY - RADIUS, y1 = camY + RADIUS;
			if (y0 < c.floor) y0 = (float) c.floor;
			if (y0 >= y1) continue;

			const float dx = c.x + 0.5f - camX, dz = c.z + 0.5f - camZ;
			float d = Mth::sqrt(dx * dx + dz * dz);
			if (d < 0.01f) d = 0.01f;

			const int hash = (c.x * 3121 + c.z * 4537 + c.x * c.z * 71) & 31;
			const float px = 0.45f, pz = (hash & 1) ? 0.45f : -0.45f;
			// texture repeats every 4 blocks: rain covers about 14 a second
			const float fall = snow ? time / 256.0f + hash / 32.0f
				: fmodf(time * 0.18f + hash / 32.0f, 1.0f);
			const float drift = snow ? Mth::sin(time * 0.01f + hash) * 0.3f : 0.0f;

			float alpha = (1.0f - d * d / (RADIUS * RADIUS)) * 0.5f + 0.4f;
			alpha = (alpha < 0 ? 0 : alpha) * rain;
			// thin out whatever is right against the eye
			if (d < 1.5f) alpha *= d / 1.5f;
			t.color(light, light, light, alpha);

			const float x = c.x + 0.5f, z = c.z + 0.5f;
			const float v0 = -y1 / 4.0f - fall, v1 = -y0 / 4.0f - fall;
			t.vertexUV(x - px, y1, z - pz, drift, v0);
			t.vertexUV(x + px, y1, z + pz, 1 + drift, v0);
			t.vertexUV(x + px, y0, z + pz, 1 + drift, v1);
			t.vertexUV(x - px, y0, z - pz, drift, v1);
		}
		t.draw();
	}

	glDepthMask(GL_TRUE);
	glEnable2(GL_ALPHA_TEST);
	glEnable2(GL_CULL_FACE);
	glDisable2(GL_BLEND);
	glPopMatrix2();
}
