#ifndef EXPERIMENT3_CLIENT_APP_HPP
#define EXPERIMENT3_CLIENT_APP_HPP

#include "../common/Protocol.hpp"

#include <string>

namespace experiment3 {

/*
 * 实验三客户端说明：
 *
 * client.exe 只负责用户交互和协议请求构造，不直接读取或修改 data 文件。
 * Session 保存当前登录身份，ClientApplication 根据菜单创建 ProtocolMessage，
 * 再通过 TcpClient 发送到服务端。
 *
 * 验收时可强调：即使客户端保存了用户名和密码，真正的权限校验仍在服务端完成。
 */

/**
 * 保存客户端当前登录状态。
 */
class Session {
private:
    /** 已登录身份：USER、COURIER 或 ADMIN。 */
    std::string role_;

    /** 已登录用户名。 */
    std::string username_;

    /** 简化控制台客户端为后续请求暂存的密码。 */
    std::string password_;

    /** 服务端登录成功后返回的会话标识。 */
    std::string sessionId_;

public:
    /** 创建空会话。 */
    Session();

    /** 更新登录状态。 */
    void login(const std::string& role, const std::string& username,
               const std::string& password, const std::string& sessionId);

    /** 清空登录状态。 */
    void logout();

    /** 返回当前是否已登录。 */
    bool loggedIn() const;

    /** 返回当前身份。 */
    const std::string& role() const;

    /** 返回当前用户名。 */
    const std::string& username() const;

    /** 返回当前密码。 */
    const std::string& password() const;

    /** 返回服务端会话标识。 */
    const std::string& sessionId() const;
};

/**
 * socket 物流系统的控制台客户端。
 */
class ClientApplication {
private:
    /** TCP 客户端连接目标。 */
    TcpClient client_;

    /** 当前登录会话。 */
    Session session_;

    /** 从标准输入读取一行。 */
    std::string readLine(const std::string& prompt) const;

    /** 配置 Windows 控制台以显示 UTF-8 中文。 */
    void configureConsoleEncoding() const;

    /** 读取一个菜单选项。 */
    int readChoice(const std::string& prompt) const;

    /** 发送一个协议请求并返回解码后的响应。 */
    ProtocolMessage send(const ProtocolMessage& request) const;

    /** 根据当前会话添加认证字段。 */
    void attachAuth(ProtocolMessage& request) const;

    /** 以用户可读形式打印响应。 */
    void printResponse(const ProtocolMessage& response) const;

    /** 处理用户注册。 */
    void registerUser();

    /** 处理登录。 */
    void login();

    /** 处理管理员添加快递员。 */
    void addCourier();

    /** 处理管理员删除快递员。 */
    void deleteCourier();

    /** 处理用户发送快递。 */
    void sendParcel();

    /** 处理用户充值。 */
    void rechargeUser();

    /** 处理用户修改密码。 */
    void changePassword();

    /** 处理用户或快递员查询余额。 */
    void queryBalance();

    /** 处理管理员分配快递员。 */
    void assignCourier();

    /** 处理快递员查看待揽收快递。 */
    void listPendingPickup();

    /** 处理快递员揽收。 */
    void courierPickup();

    /** 处理用户查看未签收快递。 */
    void listUnsigned();

    /** 处理用户签收快递。 */
    void signParcel();

    /** 处理用户快递历史查询。 */
    void listUserParcels();

    /** 处理快递员任务历史查询。 */
    void listCourierTasks();

    /** 处理管理员列表查询。 */
    void adminListData();

public:
    /** 为指定服务端创建客户端应用。 */
    ClientApplication(const std::string& host, int port);

    /** 运行菜单循环。 */
    int run();
};

} // 命名空间 experiment3

#endif
