#include <utility>
#include <boost/asio.hpp>
#include <boost/beast/core.hpp>

#include <chrono>
#include <future>
#include <iostream>
#include <string>

#include "site.hpp"

using namespace std;

namespace coursework::web {

namespace asio = boost::asio;
namespace beast = boost::beast;
using asio::ip::tcp;

const size_t MaxHeaderBytes = 16 * 1024;
const size_t MaxBodyBytes = 256 * 1024;
const int RequestTimeoutSeconds = 10;

static asio::awaitable<void> ServeConnection(tcp::socket socket, Site& site) {
    beast::tcp_stream stream(move(socket));
    beast::flat_buffer buffer;
    http::request_parser<http::string_body> parser;
    parser.header_limit(MaxHeaderBytes);
    parser.body_limit(MaxBodyBytes);

    boost::system::error_code error;
    stream.expires_after(chrono::seconds(RequestTimeoutSeconds));
    co_await http::async_read(stream, buffer, parser, asio::redirect_error(asio::use_awaitable, error));

    if (error == http::error::end_of_stream || error == beast::error::timeout ||
        error == asio::error::operation_aborted)
        co_return;

    Response response;
    if (error == http::error::body_limit) {
        response = MakeResponse(http::status::payload_too_large, "Сообщение слишком большое",
                                "text/plain; charset=utf-8");
    } else if (error) {
        response = MakeResponse(http::status::bad_request, "Неверный запрос",
                                "text/plain; charset=utf-8");
    } else {
        response = site.Handle(parser.get());
    }

    stream.expires_after(chrono::seconds(RequestTimeoutSeconds));
    co_await http::async_write(stream, response, asio::redirect_error(asio::use_awaitable, error));
    stream.socket().shutdown(tcp::socket::shutdown_send, error);
}

static asio::awaitable<void> AcceptConnections(tcp::acceptor& server, Site& site) {
    while (true) {
        tcp::socket socket = co_await server.async_accept(asio::use_awaitable);
        asio::co_spawn(server.get_executor(), ServeConnection(move(socket), site), asio::detached);
    }
}

void StartServer(Site& site, const string& host, unsigned short port) {
    asio::io_context context(1);
    tcp::acceptor server(context, tcp::endpoint(asio::ip::make_address(host), port));
    cout << "http://" << host << ':' << server.local_endpoint().port() << endl;
    future<void> serving = asio::co_spawn(context, AcceptConnections(server, site), asio::use_future);
    context.run();
    serving.get();
}

}  // namespace coursework::web
