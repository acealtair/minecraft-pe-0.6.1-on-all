#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__RedstoneTiles_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__RedstoneTiles_H__

// Redstone dust and torch, following Java's power rules. Java updates dust in a
// location dependent order; here a whole network is solved at once and its
// neighbours are told in sorted order, so a circuit always behaves the same.

#include <vector>
#include <set>
#include "TorchTile.h"
#include "../../item/Item.h"

namespace Redstone {

struct P {
	int x, y, z;
	P(int x_, int y_, int z_) : x(x_), y(y_), z(z_) {}
	bool operator<(const P& o) const {
		if (x != o.x) return x < o.x;
		if (y != o.y) return y < o.y;
		return z < o.z;
	}
};

// same order as the "dir" argument of Level::getSignal
static const int DX[6] = { 0, 0, 0, 0, -1, 1 };
static const int DY[6] = { -1, 1, 0, 0, 0, 0 };
static const int DZ[6] = { 0, 0, -1, 1, 0, 0 };

inline bool isWire(LevelSource* level, int x, int y, int z) {
	return level->getTile(x, y, z) == Tile::redStoneDust->id;
}

// the dust this dust joins towards horizontal direction d (2..5), with its height (-1, 0, 1)
inline bool wireTowards(LevelSource* level, int x, int y, int z, int d, int& dy) {
	int nx = x + DX[d], nz = z + DZ[d];
	dy = 0;
	if (isWire(level, nx, y, nz)) return true;
	dy = 1;
	if (!level->isSolidBlockingTile(x, y + 1, z) && isWire(level, nx, y + 1, nz)) return true;
	dy = -1;
	return !level->isSolidBlockingTile(nx, y, nz) && isWire(level, nx, y - 1, nz);
}

// does the dust visibly reach towards d (2..5)?
inline bool wireReaches(LevelSource* level, int x, int y, int z, int d) {
	int dy;
	if (wireTowards(level, x, y, z, d, dy)) return true;
	int t = level->getTile(x + DX[d], y, z + DZ[d]);
	return t == Tile::redstoneTorch->id || t == Tile::redstoneTorch_off->id || t == Tile::redstoneBlock->id;
}

// is the block at offset (ox, oy, oz) from a powered dust powered by it?
inline bool wirePowers(LevelSource* level, int x, int y, int z, int ox, int oy, int oz) {
	if (level->getData(x, y, z) == 0) return false;
	if (oy == -1) return true;
	if (oy != 0) return false;
	int d = oz < 0? 2 : oz > 0? 3 : ox < 0? 4 : 5;
	bool arm[6];
	int count = 0;
	for (int i = 2; i < 6; ++i)
		if ((arm[i] = wireReaches(level, x, y, z, i))) ++count;
	if (count == 0) return true;        // a lone dot powers all sides
	if (arm[d]) return true;
	return count == 1 && arm[d ^ 1];    // one arm makes a straight line
}

// power a dust gets from everything that is not dust
inline int sourcePower(Level* level, int x, int y, int z) {
	for (int d = 0; d < 6; ++d) {
		int t = level->getTile(x + DX[d], y + DY[d], z + DZ[d]);
		if (t == Tile::redstoneBlock->id) return 15;
		if (t == Tile::redstoneTorch->id) {
			// not into the block the torch hangs on
			int dir = level->getData(x + DX[d], y + DY[d], z + DZ[d]);
			int ax = x + DX[d] + (dir == 1? -1 : dir == 2? 1 : 0);
			int ay = y + DY[d] + (dir == 5 || dir == 0? -1 : 0);
			int az = z + DZ[d] + (dir == 3? -1 : dir == 4? 1 : 0);
			if (ax != x || ay != y || az != z) return 15;
		}
	}
	// a block with a lit torch under it is strongly powered
	for (int d = 0; d < 6; ++d) {
		int bx = x + DX[d], by = y + DY[d], bz = z + DZ[d];
		if (level->isSolidBlockingTile(bx, by, bz) && level->getTile(bx, by, bz) != Tile::redstoneBlock->id
				&& level->getTile(bx, by - 1, bz) == Tile::redstoneTorch->id)
			return 15;
	}
	return 0;
}

// recalculate every dust network touching (x, y, z)
inline void update(Level* level, int x, int y, int z) {
	if (level->isClientSide) return;

	std::vector<P> wires;
	std::set<P> seen;
	auto add = [&](int ax, int ay, int az) {
		if (isWire(level, ax, ay, az) && seen.insert(P(ax, ay, az)).second)
			wires.push_back(P(ax, ay, az));
	};
	// everything nearby, including dust that was only just disconnected
	add(x, y, z);
	for (int d = 0; d < 6; ++d)
		add(x + DX[d], y + DY[d], z + DZ[d]);
	for (int d = 2; d < 6; ++d) {
		add(x + DX[d], y - 1, z + DZ[d]);
		add(x + DX[d], y + 1, z + DZ[d]);
	}
	for (size_t i = 0; i < wires.size() && wires.size() < 4096; ++i) {
		const P w = wires[i];
		for (int d = 2; d < 6; ++d) {
			int dy;
			if (wireTowards(level, w.x, w.y, w.z, d, dy))
				add(w.x + DX[d], w.y + dy, w.z + DZ[d]);
		}
	}

	// flood from the strongest dust down, losing one step per block
	std::vector<P> byPower[16];
	std::vector<std::pair<P, int> > result;
	std::set<P> done;
	for (size_t i = 0; i < wires.size(); ++i) {
		int s = sourcePower(level, wires[i].x, wires[i].y, wires[i].z);
		if (s > 0) byPower[s].push_back(wires[i]);
	}
	for (int power = 15; power > 0; --power) {
		for (size_t i = 0; i < byPower[power].size(); ++i) {
			const P w = byPower[power][i];
			if (!done.insert(w).second) continue;
			result.push_back(std::make_pair(w, power));
			for (int d = 2; d < 6; ++d) {
				int dy;
				if (power > 1 && wireTowards(level, w.x, w.y, w.z, d, dy))
					byPower[power - 1].push_back(P(w.x + DX[d], w.y + dy, w.z + DZ[d]));
			}
		}
	}
	for (size_t i = 0; i < wires.size(); ++i)
		if (!done.count(wires[i])) result.push_back(std::make_pair(wires[i], 0));

	std::set<P> notify;
	for (size_t i = 0; i < result.size(); ++i) {
		const P w = result[i].first;
		if (level->getData(w.x, w.y, w.z) == result[i].second) continue;
		level->setDataNoUpdate(w.x, w.y, w.z, result[i].second);
		level->sendTileUpdated(w.x, w.y, w.z);
		notify.insert(w);
		for (int d = 0; d < 6; ++d)
			notify.insert(P(w.x + DX[d], w.y + DY[d], w.z + DZ[d]));
	}
	for (std::set<P>::iterator it = notify.begin(); it != notify.end(); ++it)
		level->updateNeighborsAt(it->x, it->y, it->z, Tile::redStoneDust->id);
}

// something that emits power appeared or went away: reach two blocks out
inline void updateAround(Level* level, int x, int y, int z, int type) {
	level->updateNeighborsAt(x, y, z, type);
	for (int d = 0; d < 6; ++d)
		level->updateNeighborsAt(x + DX[d], y + DY[d], z + DZ[d], type);
}

}

class RedstoneWireTile: public Tile
{
	typedef Tile super;
public:
	RedstoneWireTile(int id, int tex)
	:	super(id, tex, Material::decoration)
	{
		setShape(0, 0, 0, 1, 1 / 16.0f, 1);
	}

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return Tile::SHAPE_RED_DUST; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	int getResource(int data, Random* random) { return Item::redStone->id; }

	int getColor(LevelSource* level, int x, int y, int z) {
		float f = level->getData(x, y, z) / 15.0f;
		float r = f > 0? f * 0.6f + 0.4f : 0.3f;
		float g = f * f * 0.7f - 0.5f;
		float b = f * f * 0.6f - 0.7f;
		return ((int)(r * 255) << 16) | ((int)((g > 0? g : 0) * 255) << 8) | (int)((b > 0? b : 0) * 255);
	}

	bool mayPlace(Level* level, int x, int y, int z) {
		return level->isSolidBlockingTile(x, y - 1, z);
	}

	void onPlace(Level* level, int x, int y, int z) {
		Redstone::update(level, x, y, z);
		Redstone::updateAround(level, x, y, z, id);
	}

	void onRemove(Level* level, int x, int y, int z) {
		// the tile is already gone here
		Redstone::update(level, x, y, z);
		Redstone::updateAround(level, x, y, z, id);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		if (!mayPlace(level, x, y, z)) {
			spawnResources(level, x, y, z, 0);
			level->setTile(x, y, z, 0);
			return;
		}
		Redstone::update(level, x, y, z);
	}

	bool isSignalSource() { return true; }

	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return Redstone::wirePowers(level, x, y, z, -Redstone::DX[dir], -Redstone::DY[dir], -Redstone::DZ[dir]);
	}

	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return getSignal(level, x, y, z, dir);
	}
};

class RedstoneTorchTile: public TorchTile
{
	typedef TorchTile super;
	static const int DELAY = 2;
	// how often each torch switched off lately, for burning out
	static const int BURNOUT_TIME = 60;
	static const int BURNOUT_COUNT = 8;

	bool lit;
public:
	RedstoneTorchTile(int id, int tex, bool lit)
	:	super(id, tex),
		lit(lit)
	{}

	int getTickDelay() { return DELAY; }
	int getResource(int data, Random* random) { return Tile::redstoneTorch->id; }

	void onPlace(Level* level, int x, int y, int z) {
		// switching on/off keeps the side it was put on
		if (level->getData(x, y, z) == 0) super::onPlace(level, x, y, z);
		if (level->getTile(x, y, z) != id) return;
		Redstone::updateAround(level, x, y, z, id);
		schedule(level, x, y, z);
	}

	void onRemove(Level* level, int x, int y, int z) {
		Redstone::updateAround(level, x, y, z, id);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		super::neighborChanged(level, x, y, z, type);
		if (level->getTile(x, y, z) == id) schedule(level, x, y, z);
	}

	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide || level->getTile(x, y, z) != id) return;
		bool powered = isPowered(level, x, y, z);
		int data = level->getData(x, y, z);
		if (lit && powered) {
			history(level).push_back(std::make_pair(Redstone::P(x, y, z), level->getTime()));
			level->setTileAndData(x, y, z, Tile::redstoneTorch_off->id, data);
		} else if (!lit && !powered && !burntOut(level, x, y, z)) {
			level->setTileAndData(x, y, z, Tile::redstoneTorch->id, data);
		}
	}

	bool isSignalSource() { return true; }

	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		if (!lit) return false;
		int d = level->getData(x, y, z);
		// queried side is source - offset(dir); never the block it hangs on
		int ox = -Redstone::DX[dir], oy = -Redstone::DY[dir], oz = -Redstone::DZ[dir];
		if (d == 1) return ox != -1;
		if (d == 2) return ox != 1;
		if (d == 3) return oz != -1;
		if (d == 4) return oz != 1;
		return oy != -1;
	}

	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return dir == 0 && lit;    // strongly powers the block above
	}

	void animateTick(Level* level, int x, int y, int z, Random* random) {
		if (!lit) return;
		int dir = level->getData(x, y, z);
		float ox = dir == 1? -0.27f : dir == 2? 0.27f : 0;
		float oz = dir == 3? -0.27f : dir == 4? 0.27f : 0;
		float oy = dir >= 1 && dir <= 4? 0.22f : 0;
		level->addParticle(PARTICLETYPE(reddust), x + 0.5f + ox, y + 0.7f + oy, z + 0.5f + oz, 0, 0, 0);
	}

private:
	void schedule(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		if (isPowered(level, x, y, z) == lit)
			level->addToTickNextTick(x, y, z, id, DELAY);
	}

	bool isPowered(Level* level, int x, int y, int z) {
		int dir = level->getData(x, y, z);
		int d = dir == 1? 4 : dir == 2? 5 : dir == 3? 2 : dir == 4? 3 : 0;
		return level->getSignal(x + Redstone::DX[d], y + Redstone::DY[d], z + Redstone::DZ[d], d);
	}

	typedef std::vector<std::pair<Redstone::P, long> > History;

	static History& history(Level* level) {
		static History list;
		static Level* owner = NULL;
		long now = level->getTime();
		if (owner != level) list.clear();
		owner = level;
		size_t old = 0;
		while (old < list.size() && (now - list[old].second > BURNOUT_TIME || now < list[old].second)) ++old;
		list.erase(list.begin(), list.begin() + old);
		return list;
	}

	static bool burntOut(Level* level, int x, int y, int z) {
		History& list = history(level);
		int count = 0;
		for (size_t i = 0; i < list.size(); ++i) {
			const Redstone::P& p = list[i].first;
			if (p.x == x && p.y == y && p.z == z) ++count;
		}
		return count >= BURNOUT_COUNT;
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__RedstoneTiles_H__*/
