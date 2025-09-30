#include "QuestionRepository.hpp"
#include <fstream>
#include <nlohmann/json.hpp>

using nlohmann::json;
using namespace server;

std::vector<domain::Question> QuestionRepository::load_from_json_file(const std::string& path){
    std::ifstream f(path);
    json data; f >> data;
    std::vector<domain::Question> out;
    int id=1;
    for(auto& j : data){
        domain::Question q{};
        q.id = j.value("id", id++);
        q.text = j.at("text").get<std::string>();
        auto ops = j.at("options");
        for(int i=0;i<4;i++) q.options[i] = ops.at(i).get<std::string>();
        q.correctIndex = j.at("correctIndex").get<int>();
        q.timeLimitSec = j.value("timeLimit", 15);
        out.push_back(std::move(q));
    }
    return out;
}
