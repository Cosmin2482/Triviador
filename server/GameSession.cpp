#include "GameSession.hpp"
using namespace server;
using nlohmann::json;

GameSession::GameSession(int id, int minP, int maxP) : id_(id), minPlayers_(minP), maxPlayers_(maxP) {}

std::size_t GameSession::player_count() const { return players_.size(); }

void GameSession::add_player(const domain::Player& p){
    std::scoped_lock lk(mu_);
    players_.push_back(p);
    scores_[p.id] = domain::PlayerScore{p.id, p.name, 0};
}

void GameSession::load_questions(const std::vector<domain::Question>& q){
    questions_ = q;
}

void GameSession::try_start(){
    if(running_.load()) return;
    if(players_.size() >= (std::size_t)minPlayers_){
        running_.store(true);
        std::thread([this]{ game_loop(); }).detach();
    }
}

void GameSession::game_loop(){
    // Rotate through questions
    while(running_.load() && qIndex_ < questions_.size()){
        send_question();
        // wait timeLimitSec
        int sec = questions_[qIndex_].timeLimitSec;
        std::this_thread::sleep_for(std::chrono::seconds(sec));
        // show result (auto after time)
        // then next
        qIndex_++;
    }
    send_scoreboard();
    running_.store(false);
}

void GameSession::send_question(){
    const auto& q = questions_[qIndex_];
    questionStart_ = Clock::now();
    json payload{
        {"type","question"},
        {"data",{
            {"id", q.id},
            {"text", q.text},
            {"options",{ q.options[0], q.options[1], q.options[2], q.options[3] }},
            {"timeLimit", q.timeLimitSec}
        }}
    };
    if(broadcast_) broadcast_(payload.dump());
}

void GameSession::submit_answer(const std::string& playerId, int questionId, int answerIndex, double timeTakenSec){
    std::scoped_lock lk(mu_);
    if(qIndex_ == 0 || qIndex_-1 >= questions_.size()) return;
    const auto& q = questions_[qIndex_-1];
    bool correct = (q.id == questionId) && (answerIndex == q.correctIndex);
    int base = correct ? 100 : 0;
    // speed-based: faster (smaller time) => bigger bonus; cap bonus
    int bonus = correct ? std::max(0, (int)(q.timeLimitSec*10 - timeTakenSec*10)) : 0; // 0..~timeLimit*10
    int pts = base + bonus;
    auto it = scores_.find(playerId);
    if(it != scores_.end()) it->second.points += pts;

    json payload{
        {"type","result"},
        {"data",{
            {"questionId", q.id},
            {"correctIndex", q.correctIndex},
            {"correct", correct},
            {"awarded", pts}
        }}
    };
    if(broadcast_) broadcast_(payload.dump());
}

void GameSession::send_scoreboard(){
    std::vector<json> items;
    for(auto& [pid, ps] : scores_){
        items.push_back(json{{"name", ps.name}, {"points", ps.points}});
    }
    json payload{{"type","scoreboard"},{"items", items}};
    if(broadcast_) broadcast_(payload.dump());
}
