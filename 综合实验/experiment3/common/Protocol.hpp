#ifndef EXPERIMENT3_PROTOCOL_HPP
#define EXPERIMENT3_PROTOCOL_HPP

#include <map>
#include <string>

namespace experiment3 {

/*
 * 实验三公共协议与 socket 封装说明：
 *
 * 题目三要求客户端和服务器是不同进程，并通过 socket 通信。
 * common 目录中的类同时被 client 和 server 使用：
 * - ProtocolMessage：内存中的协议消息对象；
 * - ProtocolCodec：负责把对象编码成一行文本，或从文本解码回对象；
 * - SocketRuntime/TcpSocket/TcpServer/TcpClient：封装底层 socket API。
 *
 * 应用层负载格式：
 * 请求：ACTION|key=value|key=value
 * 响应：OK|message=... 或 ERR|code=...|message=...
 * TCP 传输时在负载前追加 4 字节网络序长度，避免粘包和拆包。
 *
 * 验收重点：
 * 客户端不直接操作数据文件，只把请求发给服务端；
 * 服务端收到文本协议后解码、执行业务、再编码响应。
 */

/**
 * 表示一条基于单行文本的协议消息。
 */
class ProtocolMessage {
private:
    /** 请求动作或响应状态。 */
    std::string action_;

    /** 消息携带的键值字段。 */
    std::map<std::string, std::string> fields_;

public:
    /** 创建空消息。 */
    ProtocolMessage();

    /** 创建带指定动作的消息。 */
    explicit ProtocolMessage(const std::string& action);

    /** 设置消息动作。 */
    void setAction(const std::string& action);

    /** 返回消息动作。 */
    const std::string& action() const;

    /** 设置一个协议字段。 */
    void setField(const std::string& key, const std::string& value);

    /** 判断字段是否存在。 */
    bool hasField(const std::string& key) const;

    /** 返回字段值；字段不存在时返回空字符串。 */
    std::string field(const std::string& key) const;

    /** 返回所有字段，供编码使用。 */
    const std::map<std::string, std::string>& fields() const;
};

/**
 * 负责编码和解码协议消息。
 */
class ProtocolCodec {
private:
    /** 转义字段值中的协议分隔符。 */
    static std::string escape(const std::string& value);

    /** 还原字段值中的转义分隔符。 */
    static std::string unescape(const std::string& value);

public:
    /** 将消息编码为 ACTION|key=value 文本。 */
    static std::string encode(const ProtocolMessage& message);

    /** 将 ACTION|key=value 文本解码为消息对象。 */
    static bool decode(const std::string& line, ProtocolMessage& message, std::string& error);

    /** 构造带 message 字段的 OK 响应。 */
    static ProtocolMessage ok(const std::string& message);

    /** 构造带 code 和 message 字段的 ERR 响应。 */
    static ProtocolMessage error(const std::string& code, const std::string& message);
};

/**
 * 初始化和清理平台 socket 库。
 */
class SocketRuntime {
private:
    /** socket 初始化是否成功。 */
    bool ok_;

public:
    /** 启动 socket 运行环境。 */
    SocketRuntime();

    /** 清理 socket 运行环境。 */
    ~SocketRuntime();

    /** 返回初始化是否成功。 */
    bool ok() const;
};

#ifdef _WIN32
using NativeSocket = unsigned long long;
#else
using NativeSocket = int;
#endif

/**
 * 持有一个 TCP socket 连接。
 */
class TcpSocket {
private:
    /** 操作系统原生 socket 句柄。 */
    NativeSocket socket_;

public:
    /** 创建无效 socket 包装对象。 */
    TcpSocket();

    /** 包装已有原生 socket 句柄。 */
    explicit TcpSocket(NativeSocket socket);

    /** 移动构造 socket 包装对象。 */
    TcpSocket(TcpSocket&& other) noexcept;

    /** 析构时关闭 socket。 */
    ~TcpSocket();

    /** 通过移动赋值接管另一个 socket。 */
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    /** 返回当前对象是否持有有效 socket。 */
    bool valid() const;

    /** 发送一行文本，必要时自动追加换行。 */
    bool sendLine(const std::string& line) const;

    /** 接收一行文本，不包含末尾换行。 */
    bool receiveLine(std::string& line) const;

    /** 使用 4 字节网络序长度前缀发送一条完整消息。 */
    bool sendMessage(const std::string& payload) const;

    /** 使用 4 字节网络序长度前缀接收一条完整消息。 */
    bool receiveMessage(std::string& payload) const;

    /** 如果 socket 已打开则关闭。 */
    void close();

    /** 返回原生 socket 句柄。 */
    NativeSocket native() const;

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
};

/**
 * 物流服务端进程使用的 TCP 服务器。
 */
class TcpServer {
private:
    /** 监听 socket。 */
    TcpSocket listenSocket_;

public:
    /** 创建尚未监听的服务器对象。 */
    TcpServer();

    /** 绑定并监听指定端口。 */
    bool listenOn(int port, std::string& error);

    /** 接收一个客户端连接。 */
    TcpSocket acceptClient(std::string& error) const;

    /** 关闭监听 socket。 */
    void close();
};

/**
 * 控制台客户端用于一次请求的短连接 TCP 客户端。
 */
class TcpClient {
private:
    /** 服务器主机名或地址。 */
    std::string host_;

    /** 服务器 TCP 端口。 */
    int port_;

public:
    /** 创建客户端连接目标。 */
    TcpClient(const std::string& host, int port);

    /** 发送一行请求并接收一行响应。 */
    bool request(const std::string& requestLine, std::string& responseLine, std::string& error) const;
};

} // 命名空间 experiment3

#endif
