#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <cstdlib>
#include <iostream>
#include <string>
#include <csignal>
#include "port.h"

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

using namespace std;

static volatile bool running = true;

void signal_handler(int) {
    running = false;
}

int main(int argc, char** argv)
{
    string host("localhost");
    string port = std::to_string(PORT);

    if (argc >= 3) {
        host = argv[1];
        port = argv[2];
    } else {
        std::cout <<
            "Usage: client <host> <port>\n" <<
            "Example:\n" <<
            "    client localhost 9002\n" <<
            "Using default: " << host << ":" << port << "\n";
    }

    // Exit on Ctrl+C
    std::signal(SIGINT, signal_handler);

    try
    {
        net::io_context ioc;
        tcp::resolver resolver{ioc};
        websocket::stream<tcp::socket> ws{ioc};

        auto const results = resolver.resolve(host, port);
        auto ep = net::connect(ws.next_layer(), results);

        string host_header = host + ':' + std::to_string(ep.port());

        ws.set_option(websocket::stream_base::decorator(
            [](websocket::request_type& req)
            {
                req.set(http::field::user_agent,
                    std::string(BOOST_BEAST_VERSION_STRING) +
                        " metrics-client");
            }));

        ws.handshake(host_header, "/");

        std::cout << "Connected to " << host << ":" << port << std::endl;
        std::cout << "Receiving metrics... (Ctrl+C to stop)\n" << std::endl;

        while (running)
        {
            beast::flat_buffer buffer;

            // Receive message from server
            ws.read(buffer);

            // Display received data in log
            std::cout << "[Metrics] " << beast::make_printable(buffer.data()) << std::endl;
        }

        // Close connection on normal exit
        ws.close(websocket::close_code::normal);
        std::cout << "\nConnection closed." << std::endl;
    }
    catch(beast::system_error const& se)
    {
        if(se.code() == websocket::error::closed) {
            std::cout << "\nServer closed connection." << std::endl;
        } else {
            std::cerr << "Error: " << se.code().message() << std::endl;
        }
    }
    catch(std::exception const& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
