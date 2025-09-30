#include <boost/asio.hpp>
#include <iostream>
#include <thread>
#include <chrono>
#include "../../shared/Protocol.hpp"
#include "../../shared/Utils.hpp"

using boost::asio::ip::tcp;

int main(){
    try{
        boost::asio::io_context io;
        tcp::resolver resolver(io);
        auto endpoints = resolver.resolve("127.0.0.1", "5555");
        tcp::socket socket(io);
        boost::asio::connect(socket, endpoints);

        auto send = [&](const proto::Message& m){
            auto data = proto::frame(m);
            boost::asio::write(socket, boost::asio::buffer(data));
        };

        // hello
        send({proto::MessageType::Hello, "console-"+utils::short_id()});
        // join lobby (auto)
        send({proto::MessageType::JoinLobby, "0"});

        std::thread reader([&]{
            for(;;){
                std::uint32_t len{};
                boost::system::error_code ec;
                boost::asio::read(socket, boost::asio::buffer(&len, sizeof(len)), ec);
                if(ec) break;
                std::string buf(len, '\0');
                boost::asio::read(socket, boost::asio::buffer(buf.data(), buf.size()), ec);
                if(ec) break;
                auto msg = proto::try_unframe(std::string(reinterpret_cast<char*>(&len), sizeof(len)) + buf);
                if(!msg) continue;
                std::cout << "[server] type=" << (int)msg->type << " payload=" << msg->payload << "\n";
            }
        });

        std::cout << "Type answers as: questionId answerIndex timeTakenSec (e.g., `12 0 3.2`) or 'quit'\n";
        std::string line;
        while(std::getline(std::cin, line)){
            if(line=="quit"||line=="exit") break;
            int q=0,a=0; double t=0;
            try{ std::stringstream ss(line); ss>>q>>a>>t; } catch(...){}
            send({proto::MessageType::Answer, std::to_string(q)+"|"+std::to_string(a)+"|"+std::to_string(t)});
        }
        reader.join();
    } catch(const std::exception& e){
        std::cerr << "Client error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
