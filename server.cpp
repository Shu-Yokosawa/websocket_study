#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <sstream>
#include "port.h"
#include "metrics_mac.hpp"

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

// Convert metrics to JSON string
std::string metrics_to_json(const Metrics& m) {
    std::ostringstream oss;
    oss << "{"
        << "\"cpu_percent\":" << m.cpu_percent << ","
        << "\"mem_used_bytes\":" << m.mem_used_bytes << ","
        << "\"mem_total_bytes\":" << m.mem_total_bytes << ","
        << "\"mem_used_gb\":" << (m.mem_used_bytes / (1024.0 * 1024.0 * 1024.0)) << ","
        << "\"mem_total_gb\":" << (m.mem_total_bytes / (1024.0 * 1024.0 * 1024.0)) << ","
        << "\"ts_ms\":" << m.ts_ms
        << "}";
    return oss.str();
}

// Client session: periodically send metrics
void do_session(tcp::socket socket)
{
    try
    {
        websocket::stream<tcp::socket> ws{std::move(socket)};

        ws.set_option(websocket::stream_base::decorator(
            [](websocket::response_type& res)
            {
                res.set(http::field::server,
                    std::string(BOOST_BEAST_VERSION_STRING) +
                        " metrics-server");
            }));

        ws.accept();

        std::cout << "Client connected" << std::endl;

        MacMetricsSampler sampler;

        // First call to initialize CPU delta (cannot calculate on first sample)
        sampler.sample();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        for(;;)
        {
            auto result = sampler.sample();
            if (result.has_value()) {
                std::string json = metrics_to_json(result.value());
                std::cout << "Sending: " << json << std::endl;

                ws.text(true);
                ws.write(net::buffer(json));
            }

            // Send every 1 second
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    catch(beast::system_error const& se)
    {
        if(se.code() != websocket::error::closed)
            std::cerr << "Error: " << se.code().message() << std::endl;
        else
            std::cout << "Client disconnected" << std::endl;
    }
    catch(std::exception const& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}

using namespace std;

int main(int argc, char* argv[])
{
    string str_address("0.0.0.0");
    string str_port = std::to_string(PORT);

    if (argc == 3) {
        str_address = argv[1];
        str_port = argv[2];
    } else {
        std::cout <<
            "Usage: server <address> <port>\n" <<
            "Example:\n" <<
            "    server 0.0.0.0 8080\n" <<
            "Using default: " << str_address << ":" << str_port << "\n";
    }

    auto const address = net::ip::make_address(str_address);
    auto const port = static_cast<unsigned short>(std::atoi(str_port.c_str()));

    try
    {
        net::io_context ioc{1};
        tcp::acceptor acceptor{ioc, {address, port}};

        std::cout << "Metrics server listening on " << str_address << ":" << port << std::endl;

        for(;;)
        {
            tcp::socket socket{ioc};
            acceptor.accept(socket);

            std::thread(&do_session, std::move(socket)).detach();
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
