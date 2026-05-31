#include "LogisticsSystem.hpp"

/*
 * 实验二入口文件：
 * main 只创建 ConsoleApp 并启动菜单，具体的用户/快递员/管理员业务都封装在类中。
 * 这样验收时可以说明：程序入口简单，核心职责由面向对象模块承担。
 */
int main() {
    experiment2::ConsoleApp app("data");
    return app.run();
}
