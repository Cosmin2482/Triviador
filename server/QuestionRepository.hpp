#pragma once
#include <vector>
#include <string>
#include "../shared/Models.hpp"

namespace server {
struct QuestionRepository {
    static std::vector<domain::Question> load_from_json_file(const std::string& path);
};
}
