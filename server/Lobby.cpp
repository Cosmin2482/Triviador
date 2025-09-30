#include "Lobby.hpp"
using namespace server;

Lobby::Lobby(){}

int Lobby::create_game(int minPlayers, int maxPlayers){
    std::scoped_lock lk(mu_);
    int id = nextId_++;
    auto gs = std::make_shared<GameSession>(id, minPlayers, maxPlayers);
    games_[id] = gs;
    return id;
}

std::shared_ptr<GameSession> Lobby::get_game(int gameId){
    std::scoped_lock lk(mu_);
    auto it = games_.find(gameId);
    return it==games_.end()? nullptr : it->second;
}

std::vector<Lobby::GameInfo> Lobby::list_games() const{
    std::scoped_lock lk(mu_);
    std::vector<GameInfo> v;
    v.reserve(games_.size());
    for(auto& [id, s] : games_){
        v.push_back({id, (int)s->player_count(), s->running()});
    }
    return v;
}

void Lobby::try_start_games(){
    std::scoped_lock lk(mu_);
    for(auto& [id, s] : games_) s->try_start();
}
