#ifndef NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__
#define NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__

//package net.minecraft.world.food;

class CompoundTag;
class FoodItem;
class Player;

// Without the crouch and sprint world rule food just heals, as before.
// With it there is a hunger bar.
class SimpleFoodData
{
public:
    SimpleFoodData();

    void eat(int food);
    void eat(FoodItem* item, Player* player);

    void tick(Player* player);
    void reset();
    void addExhaustion(float amount);
    int getFoodLevel() const { return food; }

    void load(CompoundTag* tag);
    void save(CompoundTag* tag);

    static bool hungerEnabled(Player* player);
private:
	int foodLevel;	// pending heal when hunger is off
	int food;
	float saturation;
	float exhaustion;
	int tickTimer;
};

#endif /*NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__*/
