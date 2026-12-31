#ifndef NET_MINECRAFT_CLIENT_GUI_COMPONENTS__ColumnScroll_H__
#define NET_MINECRAFT_CLIENT_GUI_COMPONENTS__ColumnScroll_H__

#include "../../../platform/input/Mouse.h"

// For screens too narrow for side by side widgets: everything goes in one
// column under the header, dragged up and down when it doesn't fit.
struct ColumnScroll {
	static const int MinTwoColumnWidth = 336;	// two 164 buttons and a gap
	static const int Gap = 2;
	static const int Away = -10000;

	int offset, limit, top, bottom;
	int downY, downOffset, next;
	bool dragged;

	ColumnScroll() : offset(0), limit(0), top(0), bottom(0), downY(-1), downOffset(0), next(0), dragged(false) {}

	void begin(int areaTop, int areaBottom) { top = areaTop; bottom = areaBottom; next = 0; }

	// Places a button, slider or text box; 'above' leaves room for a label.
	// Anything not fully inside the area is moved off screen.
	template <class T>
	void add(T& item, int screenWidth, int itemWidth, int above = 0) {
		const int y = top + next + above - offset;
		next += above + item.height + Gap;
		const bool visible = y - above >= top && y + item.height <= bottom;
		item.width = itemWidth;
		item.x = visible? (screenWidth - itemWidth) / 2 : Away;
		item.y = y;
	}

	// after the last add; true if the offset had to move and layout is stale
	bool end() {
		limit = next - (bottom - top);
		if (limit < 0) limit = 0;
		return clamp(offset);
	}

	void press(int y) { downY = y; downOffset = offset; dragged = false; }

	// call every frame with the pointer; true if the layout needs redoing
	bool drag(int y) {
		if (downY < 0) return false;
		if (!Mouse::isButtonDown(MouseAction::ACTION_LEFT)) { downY = -1; return false; }
		if (!dragged && (y - downY > 6 || downY - y > 6)) dragged = true;
		if (!dragged) return false;
		const int before = offset;
		offset = downOffset + downY - y;
		clamp(before);
		return offset != before;
	}

	bool wheel(int dy) {
		const int before = offset;
		offset += dy > 0? -20 : 20;
		clamp(before);
		return offset != before;
	}

private:
	bool clamp(int before) {
		if (offset > limit) offset = limit;
		if (offset < 0) offset = 0;
		return offset != before;
	}
};

#endif
