#include "CommandWorld.hpp"
#include "world/level/LevelSettings.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

#include "client/Minecraft.h"
#include "client/player/LocalPlayer.h"
#include "network/RakNetInstance.h"
#include "network/packet/MovePlayerPacket.h"
#include "network/packet/SetTimePacket.h"
#include "world/entity/player/Inventory.h"
#include "world/level/Level.h"
#include "world/level/LevelConstants.h"
#include "world/level/storage/LevelData.h"

// same rule as the other cheats: the host, in a world that allows them
static const char* refuseCheat(Minecraft& mc, Player& player) {
    if (!mc.level) return "World not loaded";
    if (&player != (Player*) mc.player) return "Only the host can use cheats!";
    if (!mc.level->getLevelData()->getAllowCheats()) return "Cheats are not allowed!";
    return NULL;
}

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

// a number, or ~ / ~5 relative to base
static bool readNumber(const std::string& text, float base, float& out) {
    const bool relative = !text.empty() && text[0] == '~';
    const char* from = text.c_str() + (relative ? 1 : 0);
    if (!relative) base = 0;
    if (!*from) {
        out = base;
        return relative;
    }
    char* end = NULL;
    const double value = strtod(from, &end);
    if (*end || !(value > -100000 && value < 100000)) return false;
    out = base + (float) value;
    return true;
}

CommandGameMode::CommandGameMode() : Command("gamemode") {}

std::string CommandGameMode::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (const char* no = refuseCheat(mc, player)) return no;
    if (args.size() != 1) return help(mc);

    const std::string mode = lower(args[0]);
    bool creative;
    if (mode == "c" || mode == "creative" || mode == "1") creative = true;
    else if (mode == "s" || mode == "survival" || mode == "0") creative = false;
    else return help(mc);

    mc.level->getLevelData()->setGameType(creative ? GameType::Creative : GameType::Survival);
    mc.player->inventory->setCreative(creative);
    mc.setIsCreativeMode(creative);
    return std::string("Game mode set to ") + (creative ? "Creative" : "Survival");
}

std::string CommandGameMode::help(Minecraft& mc) {
    return "/gamemode <survival|s|creative|c>";
}

CommandTp::CommandTp() : Command("tp") {}

std::string CommandTp::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (const char* no = refuseCheat(mc, player)) return no;
    if (args.size() < 3) return help(mc);

    // names may contain spaces, the coordinates are always the last three
    std::string name;
    for (size_t i = 0; i + 3 < args.size(); ++i)
        name += (i ? " " : "") + args[i];

    Player* target = &player;
    if (!name.empty()) {
        target = NULL;
        for (size_t i = 0; i < mc.level->players.size(); ++i)
            if (lower(mc.level->players[i]->name) == lower(name)) target = mc.level->players[i];
        if (!target) return "tp: no player called " + name;
    }

    const size_t at = args.size() - 3;
    float x, y, z;
    if (!readNumber(args[at], target->x, x)
        || !readNumber(args[at + 1], target->y - target->heightOffset, y)
        || !readNumber(args[at + 2], target->z, z)) return help(mc);

    if (x < 0.5f || x > LevelConstants::LEVEL_WIDTH - 0.5f || z < 0.5f || z > LevelConstants::LEVEL_DEPTH - 0.5f
        || y < 0 || y > 256)
        return "tp: that is outside the world";

    target->moveTo(x, y, z, target->yRot, target->xRot);
    target->xd = target->yd = target->zd = 0;
    target->fallDistance = 0;

    if (target != (Player*) mc.player) {
        MovePlayerPacket packet(target->entityId, x, y, z, target->xRot, target->yRot);
        mc.raknetInstance->send(target->owner, packet);
    }

    std::ostringstream out;
    out << "Teleported " << target->name << " to " << x << " " << y << " " << z;
    return out.str();
}

std::string CommandTp::help(Minecraft& mc) {
    return "/tp [player] <x> <y> <z>";
}

CommandTime::CommandTime() : Command("time") {}

std::string CommandTime::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (!mc.level) return "World not loaded";

    const long length = Level::TICKS_PER_DAY;
    const long now = mc.level->getTime();

    if (args.empty() || args[0] == "query") {
        std::ostringstream out;
        out << "Day " << now / length << ", time " << now % length << " of " << length;
        return out.str();
    }
    if (const char* no = refuseCheat(mc, player)) return no;
    if (args.size() != 2 || (args[0] != "set" && args[0] != "add")) return help(mc);

    const std::string word = lower(args[1]);
    long value;
    if (args[0] == "set" && word == "day") value = length / 20;
    else if (args[0] == "set" && word == "noon") value = length / 4;
    else if (args[0] == "set" && word == "night") value = length * 13 / 24;
    else if (args[0] == "set" && word == "midnight") value = length * 3 / 4;
    else {
        char* end = NULL;
        value = strtol(word.c_str(), &end, 10);
        if (word.empty() || *end || value < 0 || value > 1000000) return help(mc);
    }

    // set keeps the day count
    const long time = args[0] == "add" ? now + value : now - now % length + value % length;
    mc.level->setTime(time);
    SetTimePacket packet(time);
    mc.raknetInstance->send(packet);
    return "Time changed";
}

std::string CommandTime::help(Minecraft& mc) {
    return "/time [query|set <day|noon|night|midnight|ticks>|add <ticks>]";
}

CommandWeather::CommandWeather() : Command("weather") {}

std::string CommandWeather::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (const char* no = refuseCheat(mc, player)) return no;
    if (args.size() != 1) return help(mc);

    const std::string kind = lower(args[0]);
    if (kind != "clear" && kind != "rain" && kind != "thunder") return help(mc);
    mc.level->setWeather(kind != "clear", kind == "thunder");
    mc.level->saveLevelData();
    return "Weather set to " + kind;
}

std::string CommandWeather::help(Minecraft& mc) {
    return "/weather <clear|rain|thunder>";
}

CommandGamerule::CommandGamerule() : Command("gamerule") {}

namespace {
struct Rule {
    const char* name;
    bool WorldOptions::* field;
    bool inverted;    // the field stores the opposite
};
const Rule RULES[] = {
    { "modernMovement", &WorldOptions::crouchSprint, false },
    { "keepInventory", &WorldOptions::keepInventory, false },
    { "doDaylightCycle", &WorldOptions::daylightCycle, false },
    { "doWeatherCycle", &WorldOptions::weatherCycle, false },
    { "spawnPassiveMobs", &WorldOptions::noPassive, true },
    { "spawnHostileMobs", &WorldOptions::noHostile, true },
};
}

std::string CommandGamerule::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (!mc.level) return "World not loaded";
    if (args.size() > 2) return help(mc);

    WorldOptions& options = mc.level->getLevelData()->worldOptions;
    std::string out;
    for (const Rule& rule : RULES) {
        if (!args.empty() && lower(args[0]) != lower(rule.name)) continue;
        if (args.size() == 2) {
            if (const char* no = refuseCheat(mc, player)) return no;
            const std::string value = lower(args[1]);
            if (value != "true" && value != "false") return help(mc);
            options.*rule.field = (value == "true") != rule.inverted;
            mc.level->saveLevelData();
        }
        if (!out.empty()) out += "\n";
        out += std::string(rule.name) + " = " + (options.*rule.field != rule.inverted ? "true" : "false");
    }
    return out.empty() ? "gamerule: no rule called " + args[0] : out;
}

std::string CommandGamerule::help(Minecraft& mc) {
    return "/gamerule [rule] [true|false]";
}

CommandSeed::CommandSeed() : Command("seed") {}

std::string CommandSeed::execute(Minecraft& mc, Player& player, const std::vector<std::string>& args) {
    if (!mc.level) return "World not loaded";
    std::ostringstream out;
    out << "Seed: " << mc.level->getSeed();
    return out.str();
}

std::string CommandSeed::help(Minecraft& mc) {
    return "/seed";
}
