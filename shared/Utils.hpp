#pragma once
#include <string>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <random>

namespace utils {

inline std::string now_iso(){
    using namespace std::chrono;
    auto tp = system_clock::now();
    auto t = system_clock::to_time_t(tp);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

inline std::string short_id(){
    static thread_local std::mt19937 rng{std::random_device{}()};
    static constexpr char a[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::uniform_int_distribution<int> d(0, (int)sizeof(a)-2);
    std::string s; s.reserve(8);
    for(int i=0;i<8;i++) s.push_back(a[d(rng)]);
    return s;
}

} // namespace utils
