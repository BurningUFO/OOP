#include "ClientApp.hpp"

#include <cstdlib>
#include <string>

/*
 * 实验三客户端入口：
 * 可通过命令行参数指定服务器地址和端口，例如：
 * .\client.exe 127.0.0.1 5050
 *
 * main 只负责解析启动参数和创建 ClientApplication，菜单与网络请求封装在类中。
 */
int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    int port = 5050;
    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        port = std::atoi(argv[2]);
    }
    experiment3::ClientApplication app(host, port);
    return app.run();
}
