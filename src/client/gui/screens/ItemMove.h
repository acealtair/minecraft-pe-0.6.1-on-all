#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemMove_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__ItemMove_H__

#include "../../../world/inventory/FillingContainer.h"
#include "../../../world/item/ItemInstance.h"

// Tap a tile to pick it up (hold for more than one), tap another to put it down
namespace ItemMove {

	static const int MinHoldMs = 200;

	inline bool has(ItemInstance* item) { return item && !item->isNull() && item->count > 0; }

	// how many a press of this length picks up
	inline int countFor(int count, int heldMs) {
		if (heldMs < MinHoldMs || count <= 1) return 1;
		const float share = (heldMs - MinHoldMs) / (500.0f + 10.0f * count);
		const int wanted = (int)(share * count);
		return wanted < 1? 1 : (wanted > count? count : wanted);
	}

	// Moves onto an empty or matching tile, swaps whole stacks otherwise.
	// An endless container (the creative inventory) never changes.
	// Returns false if nothing happened.
	inline bool move(FillingContainer* from, int a, FillingContainer* to, int b, int count,
			bool fromEndless, bool toEndless) {
		ItemInstance* source = from->getItem(a);
		if (!has(source) || (from == to && a == b)) return false;
		if (count > source->count) count = source->count;

		if (toEndless) {	// putting back into creative just discards
			if (fromEndless) return false;
			from->clearSlot(a);
			return true;
		}

		ItemInstance moving(*source);
		ItemInstance* target = to->getItem(b);
		if (has(target) && !ItemInstance::isStackable(&moving, target)) {
			ItemInstance other(*target);
			to->setItem(b, &moving);
			if (!fromEndless) from->setItem(a, &other);
			return true;
		}
		const int already = has(target)? target->count : 0;
		const int room = moving.getMaxStackSize() - already;
		if (count > room) count = room;
		if (count <= 0) return false;

		const int left = source->count - count;
		moving.count = already + count;
		to->setItem(b, &moving);
		if (!fromEndless) {
			if (left <= 0) from->clearSlot(a);
			else from->getItem(a)->count = left;
		}
		return true;
	}
}

#endif
