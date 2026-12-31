#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__OreSlider_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__OreSlider_H__

#include "../components/Slider.h"
#include "../../Minecraft.h"
#include "../../../util/Mth.h"

// Three-step slider for the ore amount of a new world: sparse, normal,
// generous. Not backed by a game option.
class OreSlider: public Slider
{
public:
	OreSlider()
	:	Slider(OPTIONS_MENU_STYLE),
		step(1)
	{
		m_numSteps = 3;
		m_percentage = step / 2.0f;
	}

	// the WorldOptions::ores value for the current position
	int ores() const {
		static const int values[] = { 1, 0, 2 };
		return values[step];
	}

	void render(Minecraft* minecraft, int xm, int ym) override {
		static const char* names[] = { "Sparse", "Normal", "Generous" };
		minecraft->font->draw(std::string("Ores: ") + names[step], (float) x, (float) y + 6, 0xffffffff);
		const int fullX = x, fullWidth = width;
		x += 86;
		width -= 86;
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
		m_percentage = step / 2.0f;
	}

	// the press turned out to be a scroll: put the value back
	void cancel() {
		if (!m_mouseDownOnElement) return;
		m_mouseDownOnElement = false;
		step = before;
		m_percentage = step / 2.0f;
	}

	void tick(Minecraft* minecraft) override {
		if (!m_mouseDownOnElement) return;
		int mx = Mouse::getX(), my = Mouse::getY();
		minecraft->screen->toGUICoordinate(mx, my);
		drag(mx);
	}

private:
	void drag(int mx) {
		m_percentage = Mth::clamp(float(mx - x - 91) / float(width - 96), 0.0f, 1.0f);
		step = (int) (m_percentage * 2 + 0.5f);
	}

	int step;
	int before;
};

#endif
