#include "Protocol.hpp"

#include <cstring>
#include <sstream>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace experiment3 {

/*
 * 协议与 socket 实现说明：
 *
 * 协议负载仍是 ACTION|key=value 文本，TCP 传输时外层使用 4 字节网络序长度前缀。
 * 这种设计结构清楚，适合课程实验展示 CS 架构：
 * client.exe 建立连接 -> sendMessage(request) -> server.exe receiveMessage() -> 返回 response。
 */

ProtocolMessage::ProtocolMessage() = default;

ProtocolMessage::ProtocolMessage(const std::string& action) : action_(action) {}

void ProtocolMessage::setAction(const std::string& action) {
    action_ = action;
}

const std::string& ProtocolMessage::action() const {
    return action_;
}

void ProtocolMessage::setField(const std::string& key, const std::string& value) {
    fields_[key] = value;
}

bool ProtocolMessage::hasField(const std::string& key) const {
    return fields_.find(key) != fields_.end();
}

std::string ProtocolMessage::field(const std::string& key) const {
    std::map<std::string, std::string>::const_iterator it = fields_.find(key);
    if (it == fields_.end()) {
        return "";
    }
    return it->second;
}

const std::map<std::string, std::string>& ProtocolMessage::fields() const {
    return fields_;
}

std::string ProtocolCodec::escape(const std::string& value) {
    std::ostringstream output;
    // 对协议分隔符做百分号转义，避免用户输入中含有 | 或 = 时破坏 key=value 格式。
    for (char ch : value) {
        if (ch == '%') {
            output << "%25";
        } else if (ch == '|') {
            output << "%7C";
        } else if (ch == '=') {
            output << "%3D";
        } else if (ch == '\n') {
            output << "%0A";
        } else if (ch == '\r') {
            output << "%0D";
        } else {
            output << ch;
        }
    }
    return output.str();
}

std::string ProtocolCodec::unescape(const std::string& value) {
    std::ostringstream output;
    // 解码时把 %7C、%3D 等还原成原始字符，与 escape 成对出现。
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            std::string code = value.substr(i, 3);
            if (code == "%25") {
                output << '%';
                i += 2;
            } else if (code == "%7C") {
                output << '|';
                i += 2;
            } else if (code == "%3D") {
                output << '=';
                i += 2;
            } else if (code == "%0A") {
                output << '\n';
                i += 2;
            } else if (code == "%0D") {
                output << '\r';
                i += 2;
            } else {
                output << value[i];
            }
        } else {
            output << value[i];
        }
    }
    return output.str();
}

std::string ProtocolCodec::encode(const ProtocolMessage& message) {
    std::ostringstream output;
    // map 会按 key 排序输出字段；本协议不依赖字段顺序，服务端按 key 读取。
    output << escape(message.action());
    for (const std::map<std::string, std::string>::value_type& field : message.fields()) {
        output << '|' << escape(field.first) << '=' << escape(field.second);
    }
    return output.str();
}

bool ProtocolCodec::decode(const std::string& line, ProtocolMessage& message, std::string& error) {
    std::istringstream input(line);
    std::string part;
    if (!std::getline(input, part, '|') || part.empty()) {
        error = "missing action";
        return false;
    }
    message = ProtocolMessage(unescape(part));
    // 每个字段必须是 key=value；格式错误直接返回 BAD_REQUEST。
    while (std::getline(input, part, '|')) {
        std::size_t pos = part.find('=');
        if (pos == std::string::npos) {
            error = "field without '='";
            return false;
        }
        message.setField(unescape(part.substr(0, pos)), unescape(part.substr(pos + 1)));
    }
    return true;
}

ProtocolMessage ProtocolCodec::ok(const std::string& message) {
    ProtocolMessage response("OK");
    response.setField("message", message);
    return response;
}

ProtocolMessage ProtocolCodec::error(const std::string& code, const std::string& message) {
    ProtocolMessage response("ERR");
    response.setField("code", code);
    response.setField("message", message);
    return response;
}

SocketRuntime::SocketRuntime() : ok_(true) {
#ifdef _WIN32
    // Windows 下使用 socket 前必须 WSAStartup；Linux/macOS 不需要额外初始化。
    WSADATA data;
    ok_ = WSAStartup(MAKEWORD(2, 2), &data) == 0;
#endif
}

SocketRuntime::~SocketRuntime() {
#ifdef _WIN32
    if (ok_) {
        WSACleanup();
    }
#endif
}

bool SocketRuntime::ok() const {
    return ok_;
}

TcpSocket::TcpSocket() : socket_(static_cast<NativeSocket>(-1)) {}

TcpSocket::TcpSocket(NativeSocket socket) : socket_(socket) {}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept : socket_(other.socket_) {
    other.socket_ = static_cast<NativeSocket>(-1);
}

TcpSocket::~TcpSocket() {
    // RAII 思想：TcpSocket 对象析构时自动关闭底层 socket，避免资源泄漏。
    close();
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        socket_ = other.socket_;
        other.socket_ = static_cast<NativeSocket>(-1);
    }
    return *this;
}

bool TcpSocket::valid() const {
#ifdef _WIN32
    return socket_ != static_cast<NativeSocket>(INVALID_SOCKET);
#else
    return socket_ >= 0;
#endif
}

bool TcpSocket::sendLine(const std::string& line) const {
    if (!valid()) {
        return false;
    }
    std::string data = line;
    if (data.empty() || data[data.size() - 1] != '\n') {
        data += '\n';
    }
    std::size_t sent = 0;
    // send 可能一次只发送部分数据，所以循环直到整行全部写出。
    while (sent < data.size()) {
#ifdef _WIN32
        int n = send(static_cast<SOCKET>(socket_), data.c_str() + sent,
                     static_cast<int>(data.size() - sent), 0);
#else
        int n = send(socket_, data.c_str() + sent, data.size() - sent, 0);
#endif
        if (n <= 0) {
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

bool TcpSocket::receiveLine(std::string& line) const {
    if (!valid()) {
        return false;
    }
    line.clear();
    char ch = '\0';
    // 协议以换行作为一条消息结束标记；读取时去掉 CR/LF。
    while (true) {
#ifdef _WIN32
        int n = recv(static_cast<SOCKET>(socket_), &ch, 1, 0);
#else
        int n = recv(socket_, &ch, 1, 0);
#endif
        if (n <= 0) {
            return false;
        }
        if (ch == '\n') {
            return true;
        }
        if (ch != '\r') {
            line.push_back(ch);
        }
    }
}

bool TcpSocket::sendMessage(const std::string& payload) const {
    const std::size_t maxProtocolPayload = 64 * 1024;
    if (!valid() || payload.size() > maxProtocolPayload) {
        return false;
    }
    unsigned int length = htonl(static_cast<unsigned int>(payload.size()));
    std::string frame(sizeof(length), '\0');
    std::memcpy(&frame[0], &length, sizeof(length));
    frame += payload;
    std::size_t sent = 0;
    while (sent < frame.size()) {
#ifdef _WIN32
        int n = send(static_cast<SOCKET>(socket_), frame.c_str() + sent,
                     static_cast<int>(frame.size() - sent), 0);
#else
        int n = send(socket_, frame.c_str() + sent, frame.size() - sent, 0);
#endif
        if (n <= 0) {
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

bool TcpSocket::receiveMessage(std::string& payload) const {
    const std::size_t maxProtocolPayload = 64 * 1024;
    if (!valid()) {
        return false;
    }
    char header[4] {};
    std::size_t received = 0;
    while (received < sizeof(header)) {
#ifdef _WIN32
        int n = recv(static_cast<SOCKET>(socket_), header + received,
                     static_cast<int>(sizeof(header) - received), 0);
#else
        int n = recv(socket_, header + received, sizeof(header) - received, 0);
#endif
        if (n <= 0) {
            return false;
        }
        received += static_cast<std::size_t>(n);
    }
    unsigned int networkLength = 0;
    std::memcpy(&networkLength, header, sizeof(networkLength));
    std::size_t length = static_cast<std::size_t>(ntohl(networkLength));
    if (length > maxProtocolPayload) {
        return false;
    }
    payload.assign(length, '\0');
    received = 0;
    while (received < length) {
#ifdef _WIN32
        int n = recv(static_cast<SOCKET>(socket_), &payload[0] + received,
                     static_cast<int>(length - received), 0);
#else
        int n = recv(socket_, &payload[0] + received, length - received, 0);
#endif
        if (n <= 0) {
            return false;
        }
        received += static_cast<std::size_t>(n);
    }
    return true;
}

void TcpSocket::close() {
    if (!valid()) {
        return;
    }
#ifdef _WIN32
    closesocket(static_cast<SOCKET>(socket_));
    socket_ = static_cast<NativeSocket>(INVALID_SOCKET);
#else
    ::close(socket_);
    socket_ = -1;
#endif
}

NativeSocket TcpSocket::native() const {
    return socket_;
}

TcpServer::TcpServer() = default;

bool TcpServer::listenOn(int port, std::string& error) {
    close();
#ifdef _WIN32
    SOCKET raw = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (raw == INVALID_SOCKET) {
        error = "socket creation failed";
        return false;
    }
#else
    int raw = socket(AF_INET, SOCK_STREAM, 0);
    if (raw < 0) {
        error = "socket creation failed";
        return false;
    }
#endif
    TcpSocket holder(static_cast<NativeSocket>(raw));
    int opt = 1;
    // SO_REUSEADDR 允许程序重启后较快重新绑定同一端口，方便调试。
#ifdef _WIN32
    setsockopt(raw, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
    setsockopt(raw, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
    sockaddr_in address {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<unsigned short>(port));
    if (bind(raw, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
        error = "bind failed";
        return false;
    }
    if (::listen(raw, 16) != 0) {
        error = "listen failed";
        return false;
    }
    listenSocket_ = std::move(holder);
    return true;
}

TcpSocket TcpServer::acceptClient(std::string& error) const {
    if (!listenSocket_.valid()) {
        error = "server is not listening";
        return TcpSocket();
    }
#ifdef _WIN32
    SOCKET raw = accept(static_cast<SOCKET>(listenSocket_.native()), nullptr, nullptr);
    if (raw == INVALID_SOCKET) {
        error = "accept failed";
        return TcpSocket();
    }
#else
    int raw = accept(listenSocket_.native(), nullptr, nullptr);
    if (raw < 0) {
        error = "accept failed";
        return TcpSocket();
    }
#endif
    return TcpSocket(static_cast<NativeSocket>(raw));
}

void TcpServer::close() {
    listenSocket_.close();
}

TcpClient::TcpClient(const std::string& host, int port) : host_(host), port_(port) {}

bool TcpClient::request(const std::string& requestLine, std::string& responseLine, std::string& error) const {
    // 客户端每次请求建立一个短连接：连接服务器 -> 发送请求行 -> 接收响应行 -> 自动关闭。
    addrinfo hints {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* result = nullptr;
    std::string portText = std::to_string(port_);
    if (getaddrinfo(host_.c_str(), portText.c_str(), &hints, &result) != 0) {
        error = "cannot resolve server address";
        return false;
    }
    TcpSocket connection;
    for (addrinfo* ptr = result; ptr != nullptr; ptr = ptr->ai_next) {
#ifdef _WIN32
        SOCKET raw = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        if (raw == INVALID_SOCKET) {
            continue;
        }
#else
        int raw = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        if (raw < 0) {
            continue;
        }
#endif
        TcpSocket candidate(static_cast<NativeSocket>(raw));
        if (connect(raw, ptr->ai_addr, static_cast<int>(ptr->ai_addrlen)) == 0) {
            connection = std::move(candidate);
            break;
        }
    }
    freeaddrinfo(result);
    if (!connection.valid()) {
        error = "cannot connect to server";
        return false;
    }
    if (!connection.sendMessage(requestLine)) {
        error = "send failed";
        return false;
    }
    if (!connection.receiveMessage(responseLine)) {
        error = "receive failed";
        return false;
    }
    return true;
}

} // 命名空间 experiment3
