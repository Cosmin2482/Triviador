#pragma once
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <string>
#include "GameSession.hpp"

namespace server {

class Lobby {
public:
    struct GameInfo { int id; int playerCount; bool running; };
    Lobby();

    int create_game(int minPlayers, int maxPlayers);
    std::shared_ptr<GameSession> get_game(int gameId);
    std::vector<GameInfo> list_games() const;
    void try_start_games();

private:
    mutable std::mutex mu_;
    int nextId_{1};
    std::unordered_map<int, std::shared_ptr<GameSession>> games_;
};

} // namespace server
