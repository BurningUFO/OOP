#include "LogisticsSystem.hpp"

/*
 * 实验一入口文件：
 * main 函数保持很短，只创建 ConsoleApp 并调用 run()。
 * 这样做的目的是让主函数只负责程序启动，具体菜单、业务和文件操作都交给类完成，
 * 体现课程强调的模块化设计和面向对象职责划分。
 */
int main() {
    experiment1::ConsoleApp app("data");
    return app.run();
}
