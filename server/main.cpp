#include <boost/asio.hpp>
#include <iostream>
#include <unordered_map>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include "../shared/Protocol.hpp"
#include "../shared/Utils.hpp"
#include "Lobby.hpp"
#include "QuestionRepository.hpp"

using boost::asio::ip::tcp;

class ClientConn : public std::enable_shared_from_this<ClientConn>{
public:
    ClientConn(tcp::socket socket, server::Lobby& lobby)
        : socket_(std::move(socket)), lobby_(lobby) {}

    void start(){ read_header(); }
    void send_raw(const std::string& data){
        auto self=shared_from_this();
        boost::asio::post(socket_.get_executor(), [this,self,data]{
            bool writing = !outbox_.empty();
            outbox_.push_back(data);
            if(!writing) do_write();
        });
    }
    void send(const proto::Message& m){ send_raw(proto::frame(m)); }

private:
    void read_header(){
        auto self=shared_from_this();
        boost::asio::async_read(socket_, boost::asio::buffer(&incoming_len_, sizeof(incoming_len_)),
            [this,self](auto ec, std::size_t){
                if(!ec){
                    incoming_.resize(incoming_len_);
                    read_body();
                } else { socket_.close(); }
            });
    }
    void read_body(){
        auto self=shared_from_this();
        boost::asio::async_read(socket_, boost::asio::buffer(incoming_.data(), incoming_.size()),
            [this,self](auto ec, std::size_t){
                if(!ec){
                    auto msg = proto::try_unframe(std::string(reinterpret_cast<char*>(&incoming_len_), sizeof(incoming_len_)) + incoming_);
                    if(msg) handle(*msg);
                    read_header();
                } else { socket_.close(); }
            });
    }
    void handle(const proto::Message& m){
        if(m.type == proto::MessageType::Hello){
            name_ = m.payload.empty()? "player-"+utils::short_id() : m.payload;
        } else if(m.type == proto::MessageType::JoinLobby){
            // payload = gameId (or 0 to auto-assign)
            int gameId = 0;
            try{ gameId = std::stoi(m.payload); } catch(...) {}
            if(gameId == 0){
                // create or join smallest
                auto games = lobby_.list_games();
                if(games.empty()) gameId = lobby_.create_game(2, 6);
                else gameId = games.front().id;
            }
            auto game = lobby_.get_game(gameId);
            if(!game){
                send({proto::MessageType::Error, "{\"message\":\"invalid game\"}"});
                return;
            }
            if(playersGame_ == nullptr){
                playersGame_ = game;
                playersGame_->set_broadcast([this](const std::string& payload){
                    // forward as framed Question/Result/Scoreboard messages
                    send({proto::MessageType::Question, payload}); // reuse type field; payload JSON contains actual type
                });
                playersGame_->add_player({id_, name_});
                send({proto::MessageType::LobbyState, "{\"joined\":true}"});
                playersGame_->try_start();
            }
        } else if(m.type == proto::MessageType::Answer){
            // payload format: questionId|answer|time
            int qid=0, ans=0; double t=0;
            try{
                auto s = m.payload;
                auto p1 = s.find('|'); auto p2 = s.rfind('|');
                qid = std::stoi(s.substr(0,p1));
                ans = std::stoi(s.substr(p1+1, p2-p1-1));
                t = std::stod(s.substr(p2+1));
            }catch(...){}
            if(playersGame_) playersGame_->submit_answer(id_, qid, ans, t);
        }
    }
    void do_write(){
        auto self=shared_from_this();
        boost::asio::async_write(socket_, boost::asio::buffer(outbox_.front()), [this,self](auto ec, std::size_t){
            if(!ec){
                outbox_.pop_front();
                if(!outbox_.empty()) do_write();
            } else socket_.close();
        });
    }

    tcp::socket socket_;
    server::Lobby& lobby_;
    std::string id_ = utils::short_id();
    std::string name_ = "Player";
    std::shared_ptr<server::GameSession> playersGame_;
    std::deque<std::string> outbox_;
    std::uint32_t incoming_len_{}; std::string incoming_;
};

class Server {
public:
    Server(boost::asio::io_context& io, std::uint16_t port, const std::string& questionsPath)
        : acceptor_(io, tcp::endpoint(tcp::v4(), port)) {
        // preload one default game with questions
        auto gid = lobby_.create_game(2, 6);
        auto gs = lobby_.get_game(gid);
        gs->load_questions(server::QuestionRepository::load_from_json_file(questionsPath));
        accept();
        // start auto game-start checker
        std::thread([this]{ for(;;){ std::this_thread::sleep_for(std::chrono::seconds(2)); lobby_.try_start_games(); }}).detach();
    }
private:
    void accept(){
        acceptor_.async_accept([this](auto ec, tcp::socket socket){
            if(!ec){
                std::make_shared<ClientConn>(std::move(socket), lobby_)->start();
                std::cout << "Client connected\n";
            }
            accept();
        });
    }
    tcp::acceptor acceptor_;
    server::Lobby lobby_;
};

int main(){
    try{
        boost::asio::io_context io;
        Server s(io, 5555, "../data/questions.json");
        std::cout << "Server listening on 5555\n";
        io.run();
    } catch(const std::exception& e){
        std::cerr << "Server error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
