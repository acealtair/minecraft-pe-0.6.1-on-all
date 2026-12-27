#pragma once
#include "commands/Command.hpp"

class CommandGameMode : public Command {
public:
    CommandGameMode();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

class CommandTp : public Command {
public:
    CommandTp();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

class CommandTime : public Command {
public:
    CommandTime();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

class CommandWeather : public Command {
public:
    CommandWeather();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

class CommandGamerule : public Command {
public:
    CommandGamerule();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

class CommandSeed : public Command {
public:
    CommandSeed();
    std::string execute(Minecraft& mc, Player& player, const std::vector<std::string>& args);
    std::string help(Minecraft& mc);
};

