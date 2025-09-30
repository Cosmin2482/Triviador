#pragma once
#include <vector>
#include <string>
#include <atomic>
#include <unordered_map>
#include <functional>
#include <mutex>
#include <chrono>
#include <thread>
#include "../shared/Models.hpp"
#include <nlohmann/json.hpp>

namespace server {

class GameSession {
public:
    using Clock = std::chrono::steady_clock;
    using OnBroadcast = std::function<void(const std::string&)>;

    GameSession(int id, int minPlayers, int maxPlayers);

    int id() const { return id_; }
    bool running() const { return running_.load(); }
    std::size_t player_count() const;

    void set_broadcast(OnBroadcast cb){ broadcast_ = std::move(cb); }

    void add_player(const domain::Player& p);
    void submit_answer(const std::string& playerId, int questionId, int answerIndex, double timeTakenSec);

    void load_questions(const std::vector<domain::Question>& q);
    void try_start();

private:
    void game_loop();
    void send_question();
    void send_scoreboard();

    int id_;
    int minPlayers_;
    int maxPlayers_;
    std::atomic<bool> running_{false};
    std::vector<domain::Question> questions_;
    std::size_t qIndex_{0};
    std::unordered_map<std::string, domain::PlayerScore> scores_;
    std::vector<domain::Player> players_;
    std::mutex mu_;
    OnBroadcast broadcast_{};
    Clock::time_point questionStart_{Clock::now()};
};

} // namespace server
