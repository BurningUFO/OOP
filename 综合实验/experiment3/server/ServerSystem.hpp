#ifndef EXPERIMENT3_SERVER_SYSTEM_HPP
#define EXPERIMENT3_SERVER_SYSTEM_HPP

#include "../common/Protocol.hpp"

#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace experiment3 {

/*
 * 实验三服务端总体说明：
 *
 * server.exe 是网络版系统的核心进程，负责：
 * - 保存用户、管理员、快递员和快递数据；
 * - 校验登录身份和角色权限；
 * - 执行充值、发件、分配、揽收、签收等业务规则；
 * - 通过 TCP 返回 OK/ERR 协议响应。
 *
 * 客户端只负责构造请求和展示响应，不能直接修改 data 目录下的文本文件。
 * 这体现了 CS 架构中“业务和数据集中在服务端”的设计。
 */

/**
 * socket 服务端使用的快递状态。
 */
enum class ParcelStatus {
    PendingPickup,
    PendingSign,
    Signed
};

/**
 * 服务端文件记录使用的文本辅助工具。
 */
class TextCodec {
public:
    /** 替换会破坏竖线分隔存储格式的字符。 */
    static std::string sanitize(const std::string& value);

    /** 拆分竖线分隔记录。 */
    static std::vector<std::string> split(const std::string& line);

    /** 将字段合并为一条竖线分隔记录。 */
    static std::string join(const std::vector<std::string>& fields);

    /** 解析浮点数。 */
    static bool parseDouble(const std::string& value, double& result);

    /** 格式化金额。 */
    static std::string formatMoney(double value);

    /** 判断持久化记录行是否为空行、注释行或表头行。 */
    static bool isSkippableLine(const std::string& line);

    /** 对用户输入筛选条件执行大小写不敏感的子串匹配。 */
    static bool containsIgnoreCase(const std::string& text, const std::string& keyword);

    /** 校验手机号或联系电话的长度和字符范围。 */
    static bool isValidPhone(const std::string& phone);

    /** 去除手机号中的空格和连字符，用于账号唯一性比较。 */
    static std::string normalizePhone(const std::string& phone);

    /** 校验密码最低复杂度，避免空密码和过短密码。 */
    static bool isValidPassword(const std::string& password);

    /** 校验金额或计费参数为有限正数且不超过业务上限。 */
    static bool isValidAmount(double amount);

    /** 校验普通文本字段非空且不超过最大长度。 */
    static bool isValidText(const std::string& value, std::size_t maxLength);
};

/**
 * 服务端时间和快递单号辅助工具。
 */
class Clock {
public:
    /** 返回服务端本地时间。 */
    static std::string now();

    /** 根据日期和序号生成快递单号。 */
    static std::string parcelId(int sequence);
};

/**
 * 用户和快递员的账户基类。
 */
class AccountBase {
protected:
    /** 唯一账户用户名。 */
    std::string username_;

    /** 真实姓名。 */
    std::string name_;

    /** 联系电话。 */
    std::string phone_;

    /** 教学实验中的明文密码。 */
    std::string password_;

    /** 账户余额。 */
    double balance_;

public:
    /** 创建空账户。 */
    AccountBase();

    /** 使用全部共享字段创建账户。 */
    AccountBase(const std::string& username, const std::string& name,
                const std::string& phone, const std::string& password, double balance);

    /** 通过基类引用或指针销毁账户对象。 */
    virtual ~AccountBase();

    /** 返回用户名。 */
    const std::string& username() const;

    /** 返回真实姓名。 */
    const std::string& name() const;

    /** 返回电话号码。 */
    const std::string& phone() const;

    /** 返回余额。 */
    double balance() const;

    /** 检查密码。 */
    bool checkPassword(const std::string& password) const;

    /** 入账。 */
    void deposit(double amount);

    /** 可行时扣款。 */
    bool withdraw(double amount);

    /** 修改当前账户密码。 */
    void changePassword(const std::string& newPassword);
};

/**
 * 普通平台用户账户。
 */
class User : public AccountBase {
private:
    /** 收寄地址。 */
    std::string address_;

public:
    /** 创建空用户对象。 */
    User();

    /** 使用完整字段创建用户。 */
    User(const std::string& username, const std::string& name, const std::string& phone,
         const std::string& password, double balance, const std::string& address);

    /** 返回收寄地址。 */
    const std::string& address() const;

    /** 将用户序列化为文件记录。 */
    std::string toRecord() const;

    /** 从文件记录反序列化用户。 */
    static bool fromRecord(const std::string& line, User& user);
};

/**
 * 快递员账户。
 */
class Courier : public AccountBase {
public:
    /** 创建空快递员对象。 */
    Courier();

    /** 使用完整字段创建快递员。 */
    Courier(const std::string& username, const std::string& name,
            const std::string& phone, const std::string& password, double balance);

    /** 将快递员序列化为文件记录。 */
    std::string toRecord() const;

    /** 从文件记录反序列化快递员。 */
    static bool fromRecord(const std::string& line, Courier& courier);
};

/**
 * 管理员账户。
 */
class Admin {
private:
    /** 唯一管理员用户名。 */
    std::string username_;

    /** 管理员姓名。 */
    std::string name_;

    /** 教学实验中的明文密码。 */
    std::string password_;

    /** 公司账户余额。 */
    double balance_;

public:
    /** 创建空管理员对象。 */
    Admin();

    /** 使用完整字段创建管理员。 */
    Admin(const std::string& username, const std::string& name,
          const std::string& password, double balance);

    /** 返回管理员用户名。 */
    const std::string& username() const;

    /** 返回管理员姓名。 */
    const std::string& name() const;

    /** 返回公司账户余额。 */
    double balance() const;

    /** 检查管理员密码。 */
    bool checkPassword(const std::string& password) const;

    /** 向公司账户入账。 */
    void deposit(double amount);

    /** 余额足够时从公司账户扣款。 */
    bool withdraw(double amount);

    /** 将管理员序列化为文件记录。 */
    std::string toRecord() const;

    /** 从文件记录反序列化管理员。 */
    static bool fromRecord(const std::string& line, Admin& admin);
};

/**
 * 支持多态计价的抽象物品基类。
 */
class Item {
protected:
    /** 物品描述。 */
    std::string description_;

    /** 重量或数量。 */
    double quantity_;

public:
    /** 创建物品基类部分。 */
    Item(const std::string& description, double quantity);

    /** 支持通过基类指针正确销毁派生物品。 */
    virtual ~Item();

    /** 返回物品描述。 */
    const std::string& description() const;

    /** 返回重量或数量。 */
    double quantity() const;

    /** 计算配送费用，由派生类实现。 */
    virtual double getPrice() const = 0;

    /** 返回协议中的物品类型文本。 */
    virtual std::string typeText() const = 0;
};

/**
 * 易碎品，按 8 元/kg 计费。
 */
class FragileItem : public Item {
public:
    /** 创建易碎品对象。 */
    FragileItem(const std::string& description, double quantity);

    /** 计算易碎品配送费用。 */
    double getPrice() const override;

    /** 返回易碎品类型文本。 */
    std::string typeText() const override;
};

/**
 * 图书，按 2 元/本计费。
 */
class BookItem : public Item {
public:
    /** 创建图书物品对象。 */
    BookItem(const std::string& description, double quantity);

    /** 计算图书配送费用。 */
    double getPrice() const override;

    /** 返回图书类型文本。 */
    std::string typeText() const override;
};

/**
 * 普通物品，按 5 元/kg 计费。
 */
class NormalItem : public Item {
public:
    /** 创建普通物品对象。 */
    NormalItem(const std::string& description, double quantity);

    /** 计算普通物品配送费用。 */
    double getPrice() const override;

    /** 返回普通物品类型文本。 */
    std::string typeText() const override;
};

/**
 * 根据协议中的类型文本创建具体物品对象。
 */
class ItemFactory {
public:
    /** 创建具体物品对象并返回基类智能指针。 */
    static std::unique_ptr<Item> create(const std::string& typeText,
                                        const std::string& description,
                                        double quantity);
};

/**
 * 服务端保存的快递订单。
 */
class Parcel {
private:
    /** 唯一快递单号。 */
    std::string id_;

    /** 发件时间。 */
    std::string sendTime_;

    /** 揽收时间。 */
    std::string pickupTime_;

    /** 签收时间。 */
    std::string receiveTime_;

    /** 发件人用户名。 */
    std::string sender_;

    /** 收件人用户名。 */
    std::string receiver_;

    /** 当前快递状态。 */
    ParcelStatus status_;

    /** 物品描述。 */
    std::string description_;

    /** 物品类型文本。 */
    std::string itemType_;

    /** 物品重量或数量。 */
    double quantity_;

    /** 配送费用。 */
    double fee_;

    /** 已分配的快递员用户名。 */
    std::string courier_;

public:
    /** 创建空快递对象。 */
    Parcel();

    /** 创建从持久化记录恢复的快递对象。 */
    Parcel(const std::string& id, const std::string& sendTime, const std::string& pickupTime,
           const std::string& receiveTime, const std::string& sender, const std::string& receiver,
           ParcelStatus status, const std::string& description, const std::string& itemType,
           double quantity, double fee, const std::string& courier);

    /** 返回快递单号。 */
    const std::string& id() const;

    /** 返回发件人用户名。 */
    const std::string& sender() const;

    /** 返回收件人用户名。 */
    const std::string& receiver() const;

    /** 返回当前状态。 */
    ParcelStatus status() const;

    /** 返回快递员用户名。 */
    const std::string& courier() const;

    /** 返回配送费用。 */
    double fee() const;

    /** 判断快递是否匹配可选查询条件。 */
    bool matches(const std::string& sender, const std::string& receiver,
                 const std::string& timeText, const std::string& parcelId,
                 const std::string& statusText) const;

    /** 判断快递是否等待揽收。 */
    bool isPendingPickup() const;

    /** 判断快递是否等待签收。 */
    bool isPendingSign() const;

    /** 分配快递员。 */
    bool assignCourier(const std::string& courier);

    /** 将快递标记为已揽收。 */
    bool pickupBy(const std::string& courier, const std::string& pickupTime);

    /** 将快递标记为已签收。 */
    bool sign(const std::string& receiveTime);

    /** 将快递转换为界面展示文本。 */
    std::string summary() const;

    /** 将快递序列化为文件记录。 */
    std::string toRecord() const;

    /** 从文件记录反序列化快递。 */
    static bool fromRecord(const std::string& line, Parcel& parcel);

    /** 将状态枚举转换为协议和存储文本。 */
    static std::string statusToText(ParcelStatus status);

    /** 将文本转换为状态枚举。 */
    static bool statusFromText(const std::string& text, ParcelStatus& status);
};

/**
 * 服务端文件数据仓库。
 */
class DataStore {
private:
    /** 数据目录。 */
    std::string dataDir_;

    /** 普通用户集合。 */
    std::vector<User> users_;

    /** 管理员集合。 */
    std::vector<Admin> admins_;

    /** 快递员集合。 */
    std::vector<Courier> couriers_;

    /** 快递集合。 */
    std::vector<Parcel> parcels_;

    /** 构造数据文件路径。 */
    std::string pathOf(const std::string& fileName) const;

    /** 确保数据目录存在。 */
    void ensureDataDir() const;

public:
    /** 创建以指定目录为根的数据仓库。 */
    explicit DataStore(const std::string& dataDir);

    /** 加载全部数据文件。 */
    bool load();

    /** 保存全部数据文件。 */
    bool saveAll() const;

    /** 按用户名查找可修改的用户。 */
    User* findUser(const std::string& username);

    /** 按用户名查找只读用户。 */
    const User* findUser(const std::string& username) const;

    /** 按用户名查找可修改的管理员。 */
    Admin* findAdmin(const std::string& username);

    /** 按用户名查找只读管理员。 */
    const Admin* findAdmin(const std::string& username) const;

    /** 按用户名查找可修改的快递员。 */
    Courier* findCourier(const std::string& username);

    /** 按用户名查找只读快递员。 */
    const Courier* findCourier(const std::string& username) const;

    /** 检查普通用户和快递员账号中是否已有相同手机号。 */
    bool accountPhoneExists(const std::string& phone) const;

    /** 按单号查找可修改的快递。 */
    Parcel* findParcel(const std::string& parcelId);

    /** 添加普通用户。 */
    void addUser(const User& user);

    /** 添加快递员。 */
    void addCourier(const Courier& courier);

    /** 添加快递。 */
    void addParcel(const Parcel& parcel);

    /** 按用户名删除快递员。 */
    bool removeCourier(const std::string& username);

    /** 返回全部普通用户。 */
    const std::vector<User>& users() const;

    /** 返回全部快递员。 */
    const std::vector<Courier>& couriers() const;

    /** 返回全部快递。 */
    const std::vector<Parcel>& parcels() const;

    /** 返回下一个快递单序号。 */
    int nextParcelSequence() const;
};

/**
 * 服务端保存的登录会话。
 */
class SessionRecord {
private:
    /** 会话绑定的身份。 */
    std::string role_;

    /** 会话绑定的用户名。 */
    std::string username_;

public:
    /** 创建空会话记录。 */
    SessionRecord();

    /** 创建完整会话记录。 */
    SessionRecord(const std::string& role, const std::string& username);

    /** 返回会话身份。 */
    const std::string& role() const;

    /** 返回会话用户名。 */
    const std::string& username() const;
};

/**
 * 对协议动作开放的物流业务规则层。
 */
class LogisticsService {
private:
    /** 持久化业务数据。 */
    DataStore store_;

    /** 保护服务端共享数据和会话表的互斥锁。 */
    mutable std::mutex mutex_;

    /** 服务端生成并维护的 sessionId 到登录身份的映射。 */
    std::map<std::string, SessionRecord> sessions_;

    /** 会话序号，用于生成可追踪且不重复的 sessionId。 */
    int nextSessionSerial_;

    /** 返回可修改的默认管理员。 */
    Admin* defaultAdmin();

    /** 为受保护协议操作校验登录角色。 */
    /*
     * 网络版不能只依赖客户端菜单限制权限，因为客户端请求可以被伪造。
     * 所有受保护操作都必须在服务端通过 verifyRole 再次认证。
     */
    bool verifyRole(const std::string& role, const std::string& username,
                    const std::string& password, std::string& error) const;

    /** 创建新的服务端会话标识。 */
    std::string createSessionId(const std::string& role, const std::string& username);

    /** 按 sessionId 校验当前请求身份。 */
    bool verifySession(const std::string& requiredRole, const ProtocolMessage& request,
                       std::string& username, std::string& error) const;

    /** 处理协议中的用户注册请求。 */
    ProtocolMessage handleRegisterUser(const ProtocolMessage& request);

    /** 处理协议中的新增快递员请求。 */
    ProtocolMessage handleAddCourier(const ProtocolMessage& request);

    /** 处理登录请求。 */
    ProtocolMessage handleLogin(const ProtocolMessage& request);

    /** 处理寄件请求。 */
    ProtocolMessage handleSendParcel(const ProtocolMessage& request);

    /** 处理用户充值请求。 */
    ProtocolMessage handleRechargeUser(const ProtocolMessage& request);

    /** 处理用户修改密码请求。 */
    ProtocolMessage handleChangePassword(const ProtocolMessage& request);

    /** 处理普通用户和快递员的余额查询请求。 */
    ProtocolMessage handleQueryBalance(const ProtocolMessage& request) const;

    /** 处理协议中的删除快递员请求。 */
    ProtocolMessage handleDeleteCourier(const ProtocolMessage& request);

    /** 查询普通用户的快递历史。 */
    ProtocolMessage handleListUserParcels(const ProtocolMessage& request) const;

    /** 查询快递员的任务历史。 */
    ProtocolMessage handleListCourierTasks(const ProtocolMessage& request) const;

    /** 为管理员列出全部普通用户。 */
    ProtocolMessage handleAdminListUsers(const ProtocolMessage& request) const;

    /** 为管理员列出全部快递员。 */
    ProtocolMessage handleAdminListCouriers(const ProtocolMessage& request) const;

    /** 为管理员查询快递历史。 */
    ProtocolMessage handleAdminListParcels(const ProtocolMessage& request) const;

    /** 查询待揽收任务列表。 */
    ProtocolMessage handleListPendingPickup(const ProtocolMessage& request) const;

    /** 处理分配快递员请求。 */
    ProtocolMessage handleAssignCourier(const ProtocolMessage& request);

    /** 处理快递员揽收请求。 */
    ProtocolMessage handleCourierPickup(const ProtocolMessage& request);

    /** 查询待签收快递列表。 */
    ProtocolMessage handleListUnsigned(const ProtocolMessage& request) const;

    /** 处理快递签收请求。 */
    ProtocolMessage handleSignParcel(const ProtocolMessage& request);

    /** 处理退出登录请求。 */
    ProtocolMessage handleLogout(const ProtocolMessage& request);

public:
    /** 使用数据目录创建业务服务。 */
    explicit LogisticsService(const std::string& dataDir);

    /** 加载持久化数据。 */
    bool initialize();

    /** 分发一个已解码的协议请求。 */
    ProtocolMessage handle(const ProtocolMessage& request);
};

/**
 * socket 服务端应用。
 */
class ServerApplication {
private:
    /** 监听的 TCP 端口。 */
    int port_;

    /** 自动测试用的可选连接数限制；0 表示不限制。 */
    int maxConnections_;

    /** 业务服务对象。 */
    LogisticsService service_;

    /** 处理一个客户端连接。 */
    void handleClient(TcpSocket& client);

public:
    /** 创建服务端应用对象。 */
    ServerApplication(int port, int maxConnections, const std::string& dataDir);

    /** 运行服务端循环。 */
    int run();
};

} // 命名空间 experiment3

#endif
