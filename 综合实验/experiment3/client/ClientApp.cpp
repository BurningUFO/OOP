#include "ClientApp.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#endif

namespace experiment3 {

/*
 * 客户端实现说明：
 *
 * ClientApplication 的每个菜单函数基本遵循同一模式：
 * 1. 读取用户输入；
 * 2. 构造 ProtocolMessage，并设置 action 和字段；
 * 3. attachAuth() 自动附加当前登录身份；
 * 4. send() 通过 TcpClient 发给服务端；
 * 5. printResponse() 展示服务端返回的 OK/ERR。
 */

Session::Session() = default;

void Session::login(const std::string& role, const std::string& username,
                    const std::string& password, const std::string& sessionId) {
    // 客户端主要保存 sessionId；密码仅作兼容旧认证字段的教学实验简化。
    role_ = role;
    username_ = username;
    password_ = password;
    sessionId_ = sessionId;
}

void Session::logout() {
    role_.clear();
    username_.clear();
    password_.clear();
    sessionId_.clear();
}

bool Session::loggedIn() const {
    return !role_.empty() && !username_.empty();
}

const std::string& Session::role() const {
    return role_;
}

const std::string& Session::username() const {
    return username_;
}

const std::string& Session::password() const {
    return password_;
}

const std::string& Session::sessionId() const {
    return sessionId_;
}

ClientApplication::ClientApplication(const std::string& host, int port) : client_(host, port) {}

void ClientApplication::configureConsoleEncoding() const {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

std::string ClientApplication::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int ClientApplication::readChoice(const std::string& prompt) const {
    std::string text = readLine(prompt);
    std::istringstream input(text);
    int choice = -1;
    input >> choice;
    return choice;
}

ProtocolMessage ClientApplication::send(const ProtocolMessage& request) const {
    // 每次请求都初始化 socket 运行环境并建立一次短连接。
    SocketRuntime runtime;
    if (!runtime.ok()) {
        return ProtocolCodec::error("NETWORK_ERROR", "socket 初始化失败");
    }
    std::string responseLine;
    std::string error;
    if (!client_.request(ProtocolCodec::encode(request), responseLine, error)) {
        return ProtocolCodec::error("NETWORK_ERROR", error);
    }
    ProtocolMessage response;
    if (!ProtocolCodec::decode(responseLine, response, error)) {
        return ProtocolCodec::error("BAD_RESPONSE", error);
    }
    return response;
}

void ClientApplication::attachAuth(ProtocolMessage& request) const {
    // 统一附加认证字段，避免每个菜单函数重复写 sessionId/authUser/authPassword。
    // 真实权限判断仍在服务端 verifySession() 中完成。
    request.setField("authRole", session_.role());
    request.setField("authUser", session_.username());
    request.setField("authPassword", session_.password());
    request.setField("sessionId", session_.sessionId());
}

void ClientApplication::printResponse(const ProtocolMessage& response) const {
    if (response.action() == "OK") {
        std::cout << "[成功] " << response.field("message") << '\n';
        if (response.hasField("parcelId")) {
            std::cout << "快递单号：" << response.field("parcelId") << '\n';
        }
        if (response.hasField("fee")) {
            std::cout << "费用：" << response.field("fee") << " 元\n";
        }
        if (response.hasField("commission")) {
            std::cout << "分成：" << response.field("commission") << " 元\n";
        }
        if (response.hasField("balance")) {
            std::cout << "余额：" << response.field("balance") << " 元\n";
        }
        if (response.hasField("count")) {
            std::cout << "记录数量：" << response.field("count") << '\n';
        }
        if (response.hasField("data") && !response.field("data").empty()) {
            std::cout << response.field("data") << '\n';
        }
    } else {
        std::cout << "[失败][" << response.field("code") << "] "
                  << response.field("message") << '\n';
    }
}

void ClientApplication::registerUser() {
    std::cout << "\n========== 新用户注册 ==========\n";
    ProtocolMessage request("REGISTER_USER");
    request.setField("username", readLine("请输入用户名："));
    request.setField("name", readLine("请输入姓名："));
    request.setField("phone", readLine("请输入电话："));
    request.setField("password", readLine("请输入密码："));
    request.setField("confirmPassword", readLine("请再次输入密码："));
    request.setField("address", readLine("请输入地址："));
    if (request.field("password") != request.field("confirmPassword")) {
        std::cout << "[失败] 两次输入的密码不一致。\n";
        return;
    }
    printResponse(send(request));
}

void ClientApplication::login() {
    std::cout << "\n========== 登录 ==========\n";
    std::cout << "身份：1.用户 2.快递员 3.管理员\n";
    int roleChoice = readChoice("请选择身份：");
    std::string role;
    if (roleChoice == 1) {
        role = "USER";
    } else if (roleChoice == 2) {
        role = "COURIER";
    } else if (roleChoice == 3) {
        role = "ADMIN";
    } else {
        std::cout << "身份选择无效。\n";
        return;
    }
    std::string username = readLine("请输入用户名：");
    std::string password = readLine("请输入密码：");
    // LOGIN 请求成功后，客户端只保存会话；实际权限仍由之后每次请求在服务端校验。
    ProtocolMessage request("LOGIN");
    request.setField("role", role);
    request.setField("username", username);
    request.setField("password", password);
    ProtocolMessage response = send(request);
    printResponse(response);
    if (response.action() == "OK") {
        session_.login(role, username, password, response.field("sessionId"));
    }
}

void ClientApplication::addCourier() {
    if (session_.role() != "ADMIN") {
        std::cout << "请先以管理员身份登录。\n";
        return;
    }
    std::cout << "\n========== 添加快递员 ==========\n";
    ProtocolMessage request("ADD_COURIER");
    attachAuth(request);
    request.setField("username", readLine("请输入快递员用户名："));
    request.setField("name", readLine("请输入快递员姓名："));
    request.setField("phone", readLine("请输入快递员电话："));
    request.setField("password", readLine("请输入快递员初始密码："));
    request.setField("confirmPassword", readLine("请再次输入初始密码："));
    if (request.field("password") != request.field("confirmPassword")) {
        std::cout << "[失败] 两次输入的密码不一致。\n";
        return;
    }
    printResponse(send(request));
}

void ClientApplication::deleteCourier() {
    if (session_.role() != "ADMIN") {
        std::cout << "请先以管理员身份登录。\n";
        return;
    }
    ProtocolMessage request("DELETE_COURIER");
    attachAuth(request);
    request.setField("username", readLine("请输入要删除的快递员用户名："));
    printResponse(send(request));
}

void ClientApplication::sendParcel() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    std::cout << "\n========== 发送快递 ==========\n";
    // 客户端不传 sender 字段，服务端用 authUser 作为发件人，避免伪造发件身份。
    ProtocolMessage request("SEND_PARCEL");
    attachAuth(request);
    request.setField("receiver", readLine("请输入收件人用户名："));
    request.setField("description", readLine("请输入物品描述："));
    std::cout << "快递类型：1.易碎品（8 元/kg） 2.图书（2 元/本） 3.普通快递（5 元/kg）\n";
    int typeChoice = readChoice("请选择快递类型：");
    if (typeChoice == 1) {
        request.setField("type", "FRAGILE");
    } else if (typeChoice == 2) {
        request.setField("type", "BOOK");
    } else if (typeChoice == 3) {
        request.setField("type", "NORMAL");
    } else {
        std::cout << "快递类型无效。\n";
        return;
    }
    request.setField("quantity", readLine("请输入重量或本数："));
    printResponse(send(request));
}

void ClientApplication::rechargeUser() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    ProtocolMessage request("RECHARGE_USER");
    attachAuth(request);
    request.setField("amount", readLine("请输入充值金额："));
    printResponse(send(request));
}

void ClientApplication::changePassword() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    ProtocolMessage request("CHANGE_PASSWORD");
    attachAuth(request);
    request.setField("oldPassword", readLine("请输入原密码："));
    request.setField("newPassword", readLine("请输入新密码："));
    request.setField("confirmPassword", readLine("请再次输入新密码："));
    if (request.field("newPassword") != request.field("confirmPassword")) {
        std::cout << "[失败] 两次输入的新密码不一致。\n";
        return;
    }
    printResponse(send(request));
}

void ClientApplication::queryBalance() {
    if (session_.role() != "USER" && session_.role() != "COURIER" && session_.role() != "ADMIN") {
        std::cout << "请先以用户、快递员或管理员身份登录。\n";
        return;
    }
    ProtocolMessage request("QUERY_BALANCE");
    attachAuth(request);
    request.setField("role", session_.role());
    printResponse(send(request));
}

void ClientApplication::assignCourier() {
    if (session_.role() != "ADMIN") {
        std::cout << "请先以管理员身份登录。\n";
        return;
    }
    ProtocolMessage request("ASSIGN_COURIER");
    attachAuth(request);
    request.setField("parcelId", readLine("请输入快递单号："));
    request.setField("courier", readLine("请输入快递员用户名："));
    printResponse(send(request));
}

void ClientApplication::listPendingPickup() {
    if (session_.role() != "COURIER") {
        std::cout << "请先以快递员身份登录。\n";
        return;
    }
    ProtocolMessage request("LIST_PENDING_PICKUP");
    attachAuth(request);
    printResponse(send(request));
}

void ClientApplication::courierPickup() {
    if (session_.role() != "COURIER") {
        std::cout << "请先以快递员身份登录。\n";
        return;
    }
    ProtocolMessage request("COURIER_PICKUP");
    attachAuth(request);
    request.setField("parcelId", readLine("请输入快递单号："));
    printResponse(send(request));
}

void ClientApplication::listUnsigned() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    ProtocolMessage request("LIST_UNSIGNED");
    attachAuth(request);
    printResponse(send(request));
}

void ClientApplication::signParcel() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    ProtocolMessage request("SIGN_PARCEL");
    attachAuth(request);
    request.setField("parcelId", readLine("请输入快递单号："));
    printResponse(send(request));
}

void ClientApplication::listUserParcels() {
    if (session_.role() != "USER") {
        std::cout << "请先以用户身份登录。\n";
        return;
    }
    ProtocolMessage request("LIST_USER_PARCELS");
    attachAuth(request);
    std::cout << "提示：筛选支持模糊匹配，可只输入用户名或单号的一部分；不需要的条件直接回车。\n";
    request.setField("direction", readLine("查询方向（SENT=发出，RECEIVED=收到）："));
    request.setField("sender", readLine("发件人筛选（留空表示不限）："));
    request.setField("receiver", readLine("收件人筛选（留空表示不限）："));
    request.setField("time", readLine("时间关键词筛选（留空表示不限）："));
    request.setField("parcelId", readLine("快递单号筛选（留空表示不限）："));
    request.setField("status", readLine("状态筛选（留空表示不限）："));
    printResponse(send(request));
}

void ClientApplication::listCourierTasks() {
    if (session_.role() != "COURIER") {
        std::cout << "请先以快递员身份登录。\n";
        return;
    }
    ProtocolMessage request("LIST_COURIER_TASKS");
    attachAuth(request);
    std::cout << "提示：筛选支持模糊匹配，可只输入用户名或单号的一部分；不需要的条件直接回车。\n";
    request.setField("sender", readLine("发件人筛选（留空表示不限）："));
    request.setField("receiver", readLine("收件人筛选（留空表示不限）："));
    request.setField("time", readLine("时间关键词筛选（留空表示不限）："));
    request.setField("parcelId", readLine("快递单号筛选（留空表示不限）："));
    request.setField("status", readLine("状态筛选（留空表示不限）："));
    printResponse(send(request));
}

void ClientApplication::adminListData() {
    if (session_.role() != "ADMIN") {
        std::cout << "请先以管理员身份登录。\n";
        return;
    }
    std::cout << "管理员查询：1.用户 2.快递员 3.快递历史\n";
    int choice = readChoice("请选择：");
    ProtocolMessage request;
    if (choice == 1) {
        request.setAction("ADMIN_LIST_USERS");
    } else if (choice == 2) {
        request.setAction("ADMIN_LIST_COURIERS");
    } else if (choice == 3) {
        request.setAction("ADMIN_LIST_PARCELS");
        std::cout << "提示：筛选支持模糊匹配，可只输入用户名或单号的一部分；不需要的条件直接回车。\n";
        request.setField("sender", readLine("发件人筛选（留空表示不限）："));
        request.setField("receiver", readLine("收件人筛选（留空表示不限）："));
        request.setField("time", readLine("时间关键词筛选（留空表示不限）："));
        request.setField("parcelId", readLine("快递单号筛选（留空表示不限）："));
        request.setField("status", readLine("状态筛选（留空表示不限）："));
    } else {
        std::cout << "无效选项。\n";
        return;
    }
    attachAuth(request);
    printResponse(send(request));
}

int ClientApplication::run() {
    configureConsoleEncoding();
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统网络客户端（实验三）==========";
        if (session_.loggedIn()) {
            std::cout << "\n当前登录：" << session_.role() << " / " << session_.username();
        }
        std::cout << "\n\n"
                  << "1. 新用户注册\n"
                  << "2. 登录\n"
                  << "3. 添加快递员（管理员）\n"
                  << "4. 删除快递员（管理员）\n"
                  << "5. 用户充值\n"
                  << "6. 查询余额（用户/快递员）\n"
                  << "7. 修改密码（用户）\n"
                  << "8. 发送快递（用户）\n"
                  << "9. 分配快递员（管理员）\n"
                  << "10. 查看待揽收任务（快递员）\n"
                  << "11. 揽收快递（快递员）\n"
                  << "12. 查看未签收快递（用户）\n"
                  << "13. 签收快递（用户）\n"
                  << "14. 查询用户快递历史（用户）\n"
                  << "15. 查询快递员任务历史（快递员）\n"
                  << "16. 管理员查询数据\n"
                  << "17. 退出登录\n"
                  << "0. 退出客户端\n";
        int choice = readChoice("请选择：");
        if (choice == 1) {
            registerUser();
        } else if (choice == 2) {
            login();
        } else if (choice == 3) {
            addCourier();
        } else if (choice == 4) {
            deleteCourier();
        } else if (choice == 5) {
            rechargeUser();
        } else if (choice == 6) {
            queryBalance();
        } else if (choice == 7) {
            changePassword();
        } else if (choice == 8) {
            sendParcel();
        } else if (choice == 9) {
            assignCourier();
        } else if (choice == 10) {
            listPendingPickup();
        } else if (choice == 11) {
            courierPickup();
        } else if (choice == 12) {
            listUnsigned();
        } else if (choice == 13) {
            signParcel();
        } else if (choice == 14) {
            listUserParcels();
        } else if (choice == 15) {
            listCourierTasks();
        } else if (choice == 16) {
            adminListData();
        } else if (choice == 17) {
            if (session_.loggedIn()) {
                ProtocolMessage request("LOGOUT");
                attachAuth(request);
                printResponse(send(request));
            }
            session_.logout();
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
    return 0;
}

} // 命名空间 experiment3
