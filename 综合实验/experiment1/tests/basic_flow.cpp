#include "LogisticsSystem.hpp"

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

/*
 * 实验一自动化流程测试：
 * 测试程序不经过菜单，而是直接调用 LogisticsSystem。
 * 这能证明“业务逻辑”和“控制台界面”已经分离，核心功能可单独测试。
 */
int main() {
    // 先删除测试数据文件，保证每次测试从干净状态开始，避免历史数据影响结果。
    std::remove("tests/data_basic/users.txt");
    std::remove("tests/data_basic/admins.txt");
    std::remove("tests/data_basic/parcels.txt");

    experiment1::LogisticsSystem system("tests/data_basic");
    std::string message;
    std::string parcelId;

    if (!system.initialize()) {
        std::cout << "initialize failed\n";
        return 1;
    }
    // 基本业务链路：注册两个用户 -> 充值 -> 发件 -> 收件人签收。
    if (!system.registerUser("alice", "Alice", "10001", "pass1", "Address A", message)) {
        std::cout << "register alice failed: " << message << '\n';
        return 1;
    }
    if (system.registerUser("alice", "Alice2", "10009", "pass1", "Address A", message)) {
        std::cout << "duplicate username accepted\n";
        return 1;
    }
    if (system.registerUser("badphone", "Bad", "abc", "pass1", "Address X", message)) {
        std::cout << "invalid phone accepted\n";
        return 1;
    }
    if (system.registerUser("samephone", "SamePhone", "100-01", "pass1", "Address X", message)) {
        std::cout << "duplicate phone accepted\n";
        return 1;
    }
    if (!system.registerUser("bob", "Bob", "10002", "pass2", "Address B", message)) {
        std::cout << "register bob failed: " << message << '\n';
        return 1;
    }

    if (!system.loginUser("alice", "pass1", message)) {
        std::cout << "login failed: " << message << '\n';
        return 1;
    }
    if (!system.recharge("alice", 30.0, message)) {
        std::cout << "recharge failed: " << message << '\n';
        return 1;
    }
    if (system.recharge("alice", -1.0, message)) {
        std::cout << "negative recharge accepted\n";
        return 1;
    }
    if (system.sendParcel("alice", "nobody", "book", parcelId, message)) {
        std::cout << "missing receiver accepted\n";
        return 1;
    }
    if (!system.sendParcel("alice", "bob", "book", parcelId, message)) {
        std::cout << "send failed: " << message << '\n';
        return 1;
    }
    std::vector<experiment1::Parcel> pending = system.pendingParcelsFor("bob");
    if (pending.size() != 1) {
        std::cout << "pending count mismatch\n";
        return 1;
    }
    if (!system.signParcels("bob", std::vector<std::string>{parcelId}, message)) {
        std::cout << "sign failed: " << message << '\n';
        return 1;
    }
    if (system.signParcels("bob", std::vector<std::string>{parcelId}, message)) {
        std::cout << "duplicate sign accepted\n";
        return 1;
    }
    if (system.pendingParcelsFor("bob").size() != 0) {
        std::cout << "sign state mismatch\n";
        return 1;
    }
    std::cout << "experiment1 basic flow passed, parcel=" << parcelId << '\n';
    return 0;
}
