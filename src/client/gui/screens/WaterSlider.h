#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__WaterSlider_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__WaterSlider_H__

#include "../components/Slider.h"
#include "../../Minecraft.h"
#include "../../../util/Mth.h"

// Four-step slider for the water level of a new world. Left to right:
// none, low, normal, high. Not backed by a game option.
class WaterSlider: public Slider
{
public:
	WaterSlider()
	:	Slider(OPTIONS_MENU_STYLE),
		step(2)
	{
		m_numSteps = 4;
		m_percentage = step / 3.0f;
	}

	// the WorldOptions::water value for the current position
	int water() const {
		static const int values[] = { 3, 2, 0, 1 };
		return values[step];
	}

	void render(Minecraft* minecraft, int xm, int ym) override {
		static const char* names[] = { "Disabled", "Low", "Normal", "High" };
		minecraft->font->draw(std::string("Water: ") + names[step], (float) x, (float) y + 6, 0xffffffff);
		const int fullX = x, fullWidth = width;
		x += 80;
		width -= 80;
		Slider::render(minecraft, xm, ym);
		x = fullX;
		width = fullWidth;
	}

	void mouseClicked(Minecraft* minecraft, int mx, int my, int buttonNum) override {
		if (!pointInside(mx, my)) return;
		m_mouseDownOnElement = true;
		before = step;
		drag(mx);
	}

	void mouseReleased(Minecraft* minecraft, int mx, int my, int buttonNum) override {
		if (m_mouseDownOnElement) drag(mx);
		m_mouseDownOnElement = false;
		m_percentage = step / 3.0f;
	}

	// the press turned out to be a scroll: put the value back
	void cancel() {
		if (!m_mouseDownOnElement) return;
		m_mouseDownOnElement = false;
		step = before;
		m_percentage = step / 3.0f;
	}

	void tick(Minecraft* minecraft) override {
		if (!m_mouseDownOnElement) return;
		int mx = Mouse::getX(), my = Mouse::getY();
		minecraft->screen->toGUICoordinate(mx, my);
		drag(mx);
	}

private:
	void drag(int mx) {
		m_percentage = Mth::clamp(float(mx - x - 85) / float(width - 90), 0.0f, 1.0f);
		step = (int) (m_percentage * 3 + 0.5f);
	}

	int step;
	int before;
};

#endif
