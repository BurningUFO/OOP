#include "ServerSystem.hpp"

#include <cstdlib>
#include <string>

/*
 * 实验三服务端入口：
 * 默认监听 5050 端口，也可以用命令行指定：
 * .\server.exe 5051 20 tests\data_basic
 *
 * 参数含义：
 * argv[1] = 端口；
 * argv[2] = 最大连接数，0 表示不限制，测试时可指定 20 让服务端自动退出；
 * argv[3] = 数据目录。
 */
int main(int argc, char* argv[]) {
    int port = 5050;
    int maxConnections = 0;
    std::string dataDir = "data";
    if (argc >= 2) {
        port = std::atoi(argv[1]);
    }
    if (argc >= 3) {
        maxConnections = std::atoi(argv[2]);
    }
    if (argc >= 4) {
        dataDir = argv[3];
    }
    experiment3::ServerApplication app(port, maxConnections, dataDir);
    return app.run();
}
