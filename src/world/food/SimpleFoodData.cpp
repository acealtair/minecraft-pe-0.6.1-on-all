#include "../../network/packet/SetHealthPacket.h"
#include "../../network/RakNetInstance.h"
#include "SimpleFoodData.h"
#include "FoodConstants.h"
#include "../item/FoodItem.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/storage/LevelData.h"
#include "../Difficulty.h"
#include "../../nbt/CompoundTag.h"

SimpleFoodData::SimpleFoodData()
:	foodLevel(0)
{
	reset();
}

void SimpleFoodData::reset() {
	food = FoodConstants::MAX_FOOD;
	saturation = 5;
	exhaustion = 0;
	tickTimer = 0;
}

bool SimpleFoodData::hungerEnabled( Player* player ) {
	return player->level->getLevelData()->worldOptions.crouchSprint;
}

void SimpleFoodData::eat( int amount ) {
	foodLevel = Mth::Min(amount + foodLevel, FoodConstants::MAX_FOOD);
}

void SimpleFoodData::eat( FoodItem* item, Player* player ) {
	if (!hungerEnabled(player)) {
		eat(item->getNutrition());
		return;
	}
	food = Mth::Min(food + item->getNutrition(), FoodConstants::MAX_FOOD);
	saturation = Mth::Min(saturation + item->getNutrition() * item->getSaturationModifier() * 2, (float) food);
}

void SimpleFoodData::addExhaustion( float amount ) {
	exhaustion = Mth::Min(exhaustion + amount, 40.0f);
}

void SimpleFoodData::tick( Player* player ) {
	if (!hungerEnabled(player)) {
		if (foodLevel > 0 && player->isHurt()) {
			player->heal(foodLevel);
			foodLevel = 0;
		}
		return;
	}
	if (player->abilities.invulnerable) return;

	const int difficulty = player->level->difficulty;
	if (exhaustion > 4) {
		exhaustion -= 4;
		if (saturation > 0) saturation = Mth::Max(saturation - 1, 0.0f);
		else if (difficulty != Difficulty::PEACEFUL) food = Mth::Max(food - 1, 0);
	}

	const bool heals = food >= FoodConstants::HEAL_LEVEL && player->isHurt();
	const bool starves = food <= 0 && player->health > 0;
	if (!heals && !starves) {
		tickTimer = 0;
		return;
	}
	if (++tickTimer < FoodConstants::HEALTH_TICK_COUNT) return;
	tickTimer = 0;

	int change = 0;
	if (heals) {
		change = 1;
		addExhaustion(3);
	} else if (player->health > 10 || difficulty == Difficulty::HARD
			|| (player->health > 1 && difficulty == Difficulty::NORMAL)) {
		change = -1;
	}
	if (change == 0) return;

	if (player->level->isClientSide) {
		// the server owns health; positive means damage
		SetHealthPacket packet((signed char)(SetHealthPacket::HEALTH_MODIFY_OFFSET - change));
		player->level->raknetInstance->send(packet);
	} else if (change > 0) {
		player->heal(change);
	} else {
		player->hurt(NULL, -change);
	}
}

void SimpleFoodData::load( CompoundTag* tag ) {
	reset();
	if (!tag->contains("foodLevel")) return;
	food = tag->getInt("foodLevel");
	saturation = tag->getFloat("foodSaturation");
	exhaustion = tag->getFloat("foodExhaustion");
}

void SimpleFoodData::save( CompoundTag* tag ) {
	tag->putInt("foodLevel", food);
	tag->putFloat("foodSaturation", saturation);
	tag->putFloat("foodExhaustion", exhaustion);
}
