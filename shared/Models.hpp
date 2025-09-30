#pragma once
#include <string>
#include <array>
#include <vector>
#include <optional>

namespace domain {

struct Question {
    int id{};
    std::string text;
    std::array<std::string,4> options{};
    int correctIndex{};
    int timeLimitSec{15};
};

struct Player {
    std::string id;
    std::string name;
};

struct PlayerScore {
    std::string playerId;
    std::string name;
    int points{};
};

} // namespace domain
