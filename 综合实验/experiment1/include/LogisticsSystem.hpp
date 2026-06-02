#ifndef EXPERIMENT1_LOGISTICS_SYSTEM_HPP
#define EXPERIMENT1_LOGISTICS_SYSTEM_HPP

#include <string>
#include <vector>
#include <cstddef>

namespace experiment1 {

/*
 * 实验一总体设计说明：
 *
 * 本阶段是单机版物流系统，只包含普通用户、管理员和快递三个核心实体。
 * 课程知识点主要体现在：
 * - 封装：User/Admin/Parcel 的数据成员均为 private，通过 public 成员函数访问。
 * - 文件组织：类声明放在 .hpp，成员函数实现放在 .cpp，main.cpp 只负责启动程序。
 * - const 正确性：只查询不修改对象状态的函数标注 const。
 * - 文件流：DataStore 使用文本文件长期保存用户、管理员和快递数据。
 * - 函数重构：菜单交互、业务规则、文件读写分成 ConsoleApp、LogisticsSystem、DataStore。
 *
 *
 * ConsoleApp 负责界面输入输出；
 * LogisticsSystem 负责注册、登录、扣费、签收等业务规则；
 * DataStore 负责 load/save；
 * User/Admin/Parcel 负责保存各自数据和少量对象行为。
 */

/**
 * 实验一使用的快递状态。
 */
enum class ParcelStatus {
    PendingSign,
    Signed
};

/**
 * 为按行存储的文本文件提供简单编码辅助能力。
 */
class TextCodec {
public:
    /** 替换字段分隔符和换行符，保证记录仍可解析。 */
    static std::string sanitize(const std::string& value);

    /** 按竖线分隔符拆分一行持久化记录。 */
    static std::vector<std::string> split(const std::string& line);

    /** 将多个字段合并为一行持久化记录。 */
    static std::string join(const std::vector<std::string>& fields);

    /** 将文本转换为 double，并返回转换是否成功。 */
    static bool parseDouble(const std::string& value, double& result);

    /** 将金额格式化为两位小数。 */
    static std::string formatMoney(double value);

    /** 判断持久化记录行是否为空行、注释行或表头行。 */
    static bool isSkippableLine(const std::string& line);

    /** 对用户输入的筛选条件执行大小写不敏感的子串匹配。 */
    static bool containsIgnoreCase(const std::string& text, const std::string& keyword);

    /** 校验手机号或联系电话的长度和字符范围。 */
    static bool isValidPhone(const std::string& phone);

    /** 去除手机号中的空格和连字符，用于账号唯一性比较。 */
    static std::string normalizePhone(const std::string& phone);

    /** 校验密码最低复杂度，避免空密码和过短密码。 */
    static bool isValidPassword(const std::string& password);

    /** 校验金额为有限、正数且不超过业务上限。 */
    static bool isValidAmount(double amount);

    /** 校验普通文本字段非空且不超过最大长度。 */
    static bool isValidText(const std::string& value, std::size_t maxLength);
};

/**
 * 提供时间字符串和快递单号生成能力。
 */
class Clock {
public:
    /** 返回 yyyy-mm-dd HH:MM:SS 格式的当前本地时间。 */
    static std::string now();

    /** 根据当前日期和序号生成快递单号。 */
    static std::string parcelId(int sequence);
};

/**
 * 保存查询快递时使用的可选筛选字段。
 */
class QueryCondition {
private:
    /** 可选发件人用户名筛选条件。 */
    std::string sender_;

    /** 可选收件人用户名筛选条件。 */
    std::string receiver_;

    /** 可选时间子串筛选条件。 */
    std::string timeText_;

    /** 可选快递单号筛选条件。 */
    std::string parcelId_;

    /** 可选综合关键词筛选条件。 */
    std::string keyword_;

public:
    /** 创建空查询条件。 */
    QueryCondition();

    /** 设置发件人用户名筛选条件。 */
    void setSender(const std::string& sender);

    /** 设置收件人用户名筛选条件。 */
    void setReceiver(const std::string& receiver);

    /** 设置时间子串筛选条件。 */
    void setTimeText(const std::string& timeText);

    /** 设置快递单号筛选条件。 */
    void setParcelId(const std::string& parcelId);

    /** 设置综合关键词，用于匹配单号、用户、时间和描述。 */
    void setKeyword(const std::string& keyword);

    /** 返回发件人用户名筛选条件。 */
    const std::string& sender() const;

    /** 返回收件人用户名筛选条件。 */
    const std::string& receiver() const;

    /** 返回时间子串筛选条件。 */
    const std::string& timeText() const;

    /** 返回快递单号筛选条件。 */
    const std::string& parcelId() const;

    /** 返回综合关键词筛选条件。 */
    const std::string& keyword() const;
};

/**
 * 表示一个已注册的平台普通用户。
 */
class User {
private:
    /** 唯一登录用户名。 */
    std::string username_;

    /** 用户真实姓名或显示姓名。 */
    std::string name_;

    /** 联系电话。 */
    std::string phone_;

    /** 登录密码；教学实验中以明文保存。 */
    std::string password_;

    /** 账户余额。 */
    double balance_;

    /** 收寄地址。 */
    std::string address_;

public:
    /** 创建空用户对象。 */
    User();

    /** 使用完整属性创建用户。 */
    User(const std::string& username, const std::string& name, const std::string& phone,
         const std::string& password, double balance, const std::string& address);

    /** 返回唯一用户名。 */
    const std::string& username() const;

    /** 返回真实姓名。 */
    const std::string& name() const;

    /** 返回联系电话。 */
    const std::string& phone() const;

    /** 返回收寄地址。 */
    const std::string& address() const;

    /** 返回账户余额。 */
    double balance() const;

    /** 检查密码是否匹配当前账户。 */
    bool checkPassword(const std::string& password) const;

    /** 修改当前账户密码。 */
    void changePassword(const std::string& newPassword);

    /** 向当前账户充值。 */
    void deposit(double amount);

    /** 余额足够时扣款。 */
    bool withdraw(double amount);

    /** 将用户序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 将一行文件记录反序列化为用户对象。 */
    static bool fromRecord(const std::string& line, User& user);
};

/**
 * 表示物流公司管理员。
 */
class Admin {
private:
    /** 唯一管理员用户名。 */
    std::string username_;

    /** 管理员真实姓名。 */
    std::string name_;

    /** 登录密码；教学实验中以明文保存。 */
    std::string password_;

    /** 公司账户余额。 */
    double balance_;

public:
    /** 创建空管理员对象。 */
    Admin();

    /** 使用完整属性创建管理员。 */
    Admin(const std::string& username, const std::string& name,
          const std::string& password, double balance);

    /** 返回管理员用户名。 */
    const std::string& username() const;

    /** 返回管理员姓名。 */
    const std::string& name() const;

    /** 返回公司账户余额。 */
    double balance() const;

    /** 检查密码是否匹配当前管理员。 */
    bool checkPassword(const std::string& password) const;

    /** 向公司账户入账。 */
    void deposit(double amount);

    /** 将管理员序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 将一行文件记录反序列化为管理员对象。 */
    static bool fromRecord(const std::string& line, Admin& admin);
};

/**
 * 表示实验一中的一个快递。
 */
class Parcel {
private:
    /** 唯一快递单号。 */
    std::string id_;

    /** 寄送时间。 */
    std::string sendTime_;

    /** 签收时间；签收前为空。 */
    std::string receiveTime_;

    /** 发件人用户名。 */
    std::string sender_;

    /** 收件人用户名。 */
    std::string receiver_;

    /** 当前快递状态。 */
    ParcelStatus status_;

    /** 用户输入的物品描述。 */
    std::string description_;

public:
    /** 创建空快递对象。 */
    Parcel();

    /** 使用完整属性创建快递。 */
    Parcel(const std::string& id, const std::string& sendTime, const std::string& receiveTime,
           const std::string& sender, const std::string& receiver,
           ParcelStatus status, const std::string& description);

    /** 返回快递单号。 */
    const std::string& id() const;

    /** 返回寄送时间。 */
    const std::string& sendTime() const;

    /** 返回签收时间。 */
    const std::string& receiveTime() const;

    /** 返回发件人用户名。 */
    const std::string& sender() const;

    /** 返回收件人用户名。 */
    const std::string& receiver() const;

    /** 返回当前状态。 */
    ParcelStatus status() const;

    /** 返回物品描述。 */
    const std::string& description() const;

    /** 返回该快递是否处于待签收状态。 */
    bool isPendingSign() const;

    /** 将快递标记为已签收，并记录签收时间。 */
    bool sign(const std::string& receiveTime);

    /** 判断该快递是否匹配给定查询条件。 */
    bool matches(const QueryCondition& condition) const;

    /** 将快递序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 将一行文件记录反序列化为快递对象。 */
    static bool fromRecord(const std::string& line, Parcel& parcel);

    /** 将状态枚举转换为持久化文本。 */
    static std::string statusToText(ParcelStatus status);

    /** 将持久化文本转换为状态枚举。 */
    static bool statusFromText(const std::string& text, ParcelStatus& status);
};

/**
 * 持有所有持久化对象，并执行文件加载和保存操作。
 */
class DataStore {
private:
    /** 保存实验一数据文件的目录。 */
    std::string dataDir_;

    /** 已加载的普通用户集合。 */
    std::vector<User> users_;

    /** 已加载的管理员集合。 */
    std::vector<Admin> admins_;

    /** 已加载的快递集合。 */
    std::vector<Parcel> parcels_;

    /** 构造数据目录下的文件路径。 */
    std::string pathOf(const std::string& fileName) const;

public:
    /** 创建以指定目录为根的数据仓库。 */
    explicit DataStore(const std::string& dataDir);

    /** 加载所有文件，并在需要时创建默认管理员。 */
    bool load();

    /** 将所有集合保存到文件。 */
    bool saveAll() const;

    /** 返回所有普通用户。 */
    const std::vector<User>& users() const;

    /** 返回所有管理员。 */
    const std::vector<Admin>& admins() const;

    /** 返回所有快递。 */
    const std::vector<Parcel>& parcels() const;

    /** 按用户名查找可修改的普通用户。 */
    User* findUser(const std::string& username);

    /** 按用户名查找只读普通用户。 */
    const User* findUser(const std::string& username) const;

    /** 按手机号查找只读普通用户，用于账号手机号唯一性校验。 */
    const User* findUserByPhone(const std::string& phone) const;

    /** 按用户名查找可修改的管理员。 */
    Admin* findAdmin(const std::string& username);

    /** 按用户名查找只读管理员。 */
    const Admin* findAdmin(const std::string& username) const;

    /** 按单号查找可修改的快递。 */
    Parcel* findParcel(const std::string& parcelId);

    /** 添加一个新用户。 */
    void addUser(const User& user);

    /** 添加一个新快递。 */
    void addParcel(const Parcel& parcel);

    /** 返回下一个快递序号。 */
    int nextParcelSequence() const;
};

/**
 * 实现实验一业务规则。
 */
class LogisticsSystem {
private:
    /*
     * 组合关系：LogisticsSystem 拥有一个 DataStore。
     * 这不是继承关系，因为业务系统“不是一种”数据仓库，而是“使用/包含”数据仓库。
     */
    /** 使用文件保存全部业务对象的数据仓库。 */
    DataStore store_;

public:
    /** 使用数据目录创建系统。 */
    explicit LogisticsSystem(const std::string& dataDir);

    /** 在菜单启动前加载持久化数据。 */
    bool initialize();

    /** 完成唯一性和输入检查后注册新用户。 */
    bool registerUser(const std::string& username, const std::string& name, const std::string& phone,
                      const std::string& password, const std::string& address, std::string& message);

    /** 认证普通用户。 */
    bool loginUser(const std::string& username, const std::string& password, std::string& message) const;

    /** 认证管理员。 */
    bool loginAdmin(const std::string& username, const std::string& password, std::string& message) const;

    /** 验证旧密码后修改用户密码。 */
    bool changePassword(const std::string& username, const std::string& oldPassword,
                        const std::string& newPassword, std::string& message);

    /** 为用户账户充值。 */
    bool recharge(const std::string& username, double amount, std::string& message);

    /** 发送快递并将固定费用转入管理员账户。 */
    bool sendParcel(const std::string& sender, const std::string& receiver,
                    const std::string& description, std::string& parcelId, std::string& message);

    /** 为收件人签收选中的待签收快递。 */
    bool signParcels(const std::string& receiver, const std::vector<std::string>& parcelIds,
                     std::string& message);

    /** 查询某用户可见的快递。 */
    std::vector<Parcel> searchUserParcels(const std::string& username, bool sent,
                                          const QueryCondition& condition) const;

    /** 查询全部快递，供管理员使用。 */
    std::vector<Parcel> searchAllParcels(const QueryCondition& condition) const;

    /** 返回指定收件人的待签收快递。 */
    std::vector<Parcel> pendingParcelsFor(const std::string& username) const;

    /** 返回所有用户，供管理员展示。 */
    const std::vector<User>& users() const;

    /** 返回所有管理员，供管理员展示。 */
    const std::vector<Admin>& admins() const;

    /** 返回指定用户余额；用户不存在时返回 -1。 */
    double balanceOf(const std::string& username) const;

    /** 将当前数据刷新保存到文件。 */
    bool save() const;
};

/**
 * 实验一的控制台前端。
 */
class ConsoleApp {
private:
    /** 菜单使用的业务系统。 */
    LogisticsSystem system_;

    /** 显示提示后从标准输入读取一行。 */
    std::string readLine(const std::string& prompt) const;

    /** 配置 Windows 控制台以显示 UTF-8 中文。 */
    void configureConsoleEncoding() const;

    /** 从标准输入读取正金额。 */
    double readAmount(const std::string& prompt) const;

    /** 从标准输入读取一个整数选项。 */
    int readChoice(const std::string& prompt) const;

    /** 以紧凑表格形式打印一个快递。 */
    void printParcel(const Parcel& parcel) const;

    /** 将快递状态转换为中文界面文本。 */
    std::string statusText(ParcelStatus status) const;

    /** 打印快递列表。 */
    void printParcels(const std::vector<Parcel>& parcels) const;

    /** 读取可选快递查询筛选条件。 */
    QueryCondition readQueryCondition() const;

    /** 处理普通用户登录后的菜单。 */
    void userMenu(const std::string& username);

    /** 处理管理员登录后的菜单。 */
    void adminMenu(const std::string& username);

    /** 处理用户注册。 */
    void registerUser();

    /** 处理普通用户登录。 */
    void loginUser();

    /** 处理管理员登录。 */
    void loginAdmin();

public:
    /** 使用数据目录创建控制台应用。 */
    explicit ConsoleApp(const std::string& dataDir);

    /** 运行完整菜单循环。 */
    int run();
};

} // 命名空间 experiment1

#endif
