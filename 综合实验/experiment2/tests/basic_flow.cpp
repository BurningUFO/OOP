#include "LogisticsSystem.hpp"

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

/*
 * 实验二自动化流程测试：
 * 直接调用 LogisticsSystem 验证完整业务链路，覆盖多态计费、分配、揽收、分成和签收。
 */
int main() {
    // 删除测试夹具数据，保证测试可重复运行。
    std::remove("tests/data_basic/users.txt");
    std::remove("tests/data_basic/admins.txt");
    std::remove("tests/data_basic/couriers.txt");
    std::remove("tests/data_basic/parcels.txt");

    experiment2::LogisticsSystem system("tests/data_basic");
    std::string message;
    std::string parcelId;

    if (!system.initialize()) {
        std::cout << "initialize failed\n";
        return 1;
    }
    if (!system.registerUser("alice", "Alice", "10001", "pass1", "Address A", message)) {
        std::cout << "register alice failed: " << message << '\n';
        return 1;
    }
    if (system.registerUser("alice", "Alice2", "10009", "pass1", "Address A", message)) {
        std::cout << "duplicate user accepted\n";
        return 1;
    }
    if (system.registerUser("badphone", "Bad", "abc", "pass1", "Address X", message)) {
        std::cout << "invalid user phone accepted\n";
        return 1;
    }
    if (system.registerUser("samephone", "SamePhone", "100-01", "pass1", "Address X", message)) {
        std::cout << "duplicate user phone accepted\n";
        return 1;
    }
    if (!system.registerUser("bob", "Bob", "10002", "pass2", "Address B", message)) {
        std::cout << "register bob failed: " << message << '\n';
        return 1;
    }
    if (!system.rechargeUser("alice", 100.0, message)) {
        std::cout << "recharge failed: " << message << '\n';
        return 1;
    }
    if (!system.addCourier("carl", "Carl", "10003", "pass3", message)) {
        std::cout << "add courier failed: " << message << '\n';
        return 1;
    }
    if (system.addCourier("carl", "Carl2", "10004", "pass4", message)) {
        std::cout << "duplicate courier accepted\n";
        return 1;
    }
    if (system.addCourier("badcourier", "Bad", "x", "pass4", message)) {
        std::cout << "invalid courier phone accepted\n";
        return 1;
    }
    if (system.addCourier("sharedphone", "SharedPhone", "100-01", "pass4", message)) {
        std::cout << "duplicate account phone accepted\n";
        return 1;
    }
    // 易碎品 2kg，按 8 元/kg 计费，总费用应为 16 元。
    if (!system.sendParcel("alice", "bob", "fragile glass", "FRAGILE", 2.0, parcelId, message)) {
        std::cout << "send failed: " << message << '\n';
        return 1;
    }
    if (system.sendParcel("alice", "bob", "bad books", "BOOK", 1.5, parcelId, message)) {
        std::cout << "fractional book quantity accepted\n";
        return 1;
    }
    if (system.userBalanceOf("alice") != 84.0) {
        std::cout << "fee calculation mismatch\n";
        return 1;
    }
    if (!system.assignCourier(parcelId, "carl", message)) {
        std::cout << "assign failed: " << message << '\n';
        return 1;
    }
    if (system.pendingPickupParcelsForCourier("carl").size() != 1) {
        std::cout << "pending pickup mismatch\n";
        return 1;
    }
    if (!system.pickupParcels("carl", std::vector<std::string>{parcelId}, message)) {
        std::cout << "pickup failed: " << message << '\n';
        return 1;
    }
    if (system.pickupParcels("carl", std::vector<std::string>{parcelId}, message)) {
        std::cout << "duplicate pickup accepted\n";
        return 1;
    }
    // 快递员分成为 16 元的 50%，即 8 元。
    if (system.courierBalanceOf("carl") != 8.0) {
        std::cout << "courier commission mismatch\n";
        return 1;
    }
    if (system.pendingSignParcelsFor("bob").size() != 1) {
        std::cout << "pending sign mismatch\n";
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
    if (!system.pendingSignParcelsFor("bob").empty()) {
        std::cout << "signed state mismatch\n";
        return 1;
    }
    std::cout << "experiment2 basic flow passed, parcel=" << parcelId << '\n';
    return 0;
}
