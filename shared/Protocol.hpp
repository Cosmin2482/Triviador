#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <cstring>

namespace proto {

enum class MessageType : std::uint8_t {
    Hello = 1,
    JoinLobby = 2,
    LobbyState = 3,
    CreateGame = 4,
    StartGame = 5,
    Question = 6,
    Answer = 7,
    Result = 8,
    Scoreboard = 9,
    Error = 10,
    Goodbye = 11
};

struct Message {
    MessageType type{};
    std::string payload; // JSON string
};

inline std::string frame(const Message& m){
    std::string buf;
    buf.push_back(static_cast<char>(m.type));
    buf += m.payload;
    std::uint32_t len = static_cast<std::uint32_t>(buf.size());
    std::string out(sizeof(len)+buf.size(), '\0');
    std::memcpy(out.data(), &len, sizeof(len));
    std::memcpy(out.data()+sizeof(len), buf.data(), buf.size());
    return out;
}

inline std::optional<Message> try_unframe(const std::string& in){
    if(in.size() < 5) return std::nullopt;
    std::uint32_t len{};
    std::memcpy(&len, in.data(), sizeof(len));
    if(in.size() < sizeof(len)+len) return std::nullopt;
    Message m{};
    const char* b = in.data()+sizeof(len);
    m.type = static_cast<MessageType>(static_cast<unsigned char>(b[0]));
    m.payload.assign(b+1, len-1);
    return m;
}

} // namespace proto
