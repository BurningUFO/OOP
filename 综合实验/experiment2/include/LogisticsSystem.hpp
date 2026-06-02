#ifndef EXPERIMENT2_LOGISTICS_SYSTEM_HPP
#define EXPERIMENT2_LOGISTICS_SYSTEM_HPP

#include <memory>
#include <string>
#include <vector>
#include <cstddef>

namespace experiment2 {

/*
 * 实验二总体设计说明：
 *
 * 实验二在实验一基础上增加快递员和快递分类，重点体现继承、多态和更完整的状态流转。
 *
 * 课程知识点对应：
 * - 继承：User 和 Courier 继承 AccountBase，复用用户名、姓名、电话、密码和余额。
 * - 抽象类/多态：Item 定义纯虚函数 getPrice()，FragileItem/BookItem/NormalItem 各自实现计费规则。
 * - 智能指针：ItemFactory 返回 std::unique_ptr<Item>，避免手动 delete 多态对象。
 * - 枚举状态：ParcelStatus 明确表达待揽收、待签收、已签收，避免使用魔法字符串控制业务。
 * - 组合与职责划分：LogisticsSystem 组合 DataStore，ConsoleApp 组合 LogisticsSystem。
 *
 * 业务状态流转：
 * sendParcel -> PENDING_PICKUP
 * assignCourier -> 仍为 PENDING_PICKUP，但记录 courier
 * pickupParcels -> PENDING_SIGN，并支付快递员 50% 分成
 * signParcels -> SIGNED
 */

/**
 * 增强版单机程序使用的快递状态。
 */
enum class ParcelStatus {
    PendingPickup,
    PendingSign,
    Signed
};

/**
 * 支持的快递物品类别。
 */
enum class ItemType {
    Fragile,
    Book,
    Normal
};

/**
 * 为竖线分隔的文本记录提供编码辅助能力。
 */
class TextCodec {
public:
    /** 写入文件前替换保留字符。 */
    static std::string sanitize(const std::string& value);

    /** 按竖线分隔符拆分一条持久化记录。 */
    static std::vector<std::string> split(const std::string& line);

    /** 将字段合并为一条持久化记录。 */
    static std::string join(const std::vector<std::string>& fields);

    /** 解析浮点数，并拒绝非法文本。 */
    static bool parseDouble(const std::string& value, double& result);

    /** 将金额格式化为两位小数。 */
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
 * 提供本地时间字符串和快递单号生成能力。
 */
class Clock {
public:
    /** 返回 yyyy-mm-dd HH:MM:SS 格式的当前本地时间。 */
    static std::string now();

    /** 根据日期和持久化序号生成快递单号。 */
    static std::string parcelId(int sequence);
};

/**
 * 保存快递查询使用的可选筛选条件。
 */
class QueryCondition {
private:
    /** 可选发件人用户名。 */
    std::string sender_;

    /** 可选收件人用户名。 */
    std::string receiver_;

    /** 可选时间子串。 */
    std::string timeText_;

    /** 可选快递单号。 */
    std::string parcelId_;

    /** 可选状态文本。 */
    std::string statusText_;

    /** 可选综合关键词。 */
    std::string keyword_;

public:
    /** 创建空查询条件。 */
    QueryCondition();

    /** 设置发件人筛选条件。 */
    void setSender(const std::string& sender);

    /** 设置收件人筛选条件。 */
    void setReceiver(const std::string& receiver);

    /** 设置时间子串筛选条件。 */
    void setTimeText(const std::string& timeText);

    /** 设置快递单号筛选条件。 */
    void setParcelId(const std::string& parcelId);

    /** 设置状态筛选条件。 */
    void setStatusText(const std::string& statusText);

    /** 设置综合关键词，用于匹配单号、用户、状态、时间和描述。 */
    void setKeyword(const std::string& keyword);

    /** 返回发件人筛选条件。 */
    const std::string& sender() const;

    /** 返回收件人筛选条件。 */
    const std::string& receiver() const;

    /** 返回时间子串筛选条件。 */
    const std::string& timeText() const;

    /** 返回快递单号筛选条件。 */
    const std::string& parcelId() const;

    /** 返回状态筛选条件。 */
    const std::string& statusText() const;

    /** 返回综合关键词筛选条件。 */
    const std::string& keyword() const;
};

/**
 * 普通用户和快递员共享的账户基类。
 */
class AccountBase {
protected:
    /** 唯一登录用户名。 */
    std::string username_;

    /** 真实姓名。 */
    std::string name_;

    /** 联系电话。 */
    std::string phone_;

    /** 教学实验中使用的明文密码。 */
    std::string password_;

    /** 账户余额。 */
    double balance_;

public:
    /** 创建空账户。 */
    AccountBase();

    /** 使用全部共享字段创建账户。 */
    AccountBase(const std::string& username, const std::string& name, const std::string& phone,
                const std::string& password, double balance);

    /** 需要通过基类指针销毁对象时使用的虚析构函数。 */
    /*
     * 基类析构函数写成 virtual 是继承体系中的重要习惯：
     * 如果将来通过 AccountBase* 指向 User/Courier 并 delete，
     * virtual 析构能保证派生类析构也被调用。
     */
    virtual ~AccountBase();

    /** 返回唯一用户名。 */
    const std::string& username() const;

    /** 返回真实姓名。 */
    const std::string& name() const;

    /** 返回联系电话。 */
    const std::string& phone() const;

    /** 返回账户余额。 */
    double balance() const;

    /** 检查给定密码是否匹配当前账户。 */
    bool checkPassword(const std::string& password) const;

    /** 修改账户密码。 */
    void changePassword(const std::string& newPassword);

    /** 向账户入账。 */
    void deposit(double amount);

    /** 余额足够时从账户扣款。 */
    bool withdraw(double amount);
};

/**
 * 带收寄地址的普通平台用户。
 */
class User : public AccountBase {
private:
    /** 用户收寄地址。 */
    std::string address_;

public:
    /** 创建空用户。 */
    User();

    /** 使用全部必需字段创建用户。 */
    User(const std::string& username, const std::string& name, const std::string& phone,
         const std::string& password, double balance, const std::string& address);

    /** 返回收寄地址。 */
    const std::string& address() const;

    /** 将用户序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 反序列化一条用户记录。 */
    static bool fromRecord(const std::string& line, User& user);
};

/**
 * 由管理员管理的快递员账户。
 */
class Courier : public AccountBase {
public:
    /** 创建空快递员对象。 */
    Courier();

    /** 使用全部必需字段创建快递员。 */
    Courier(const std::string& username, const std::string& name, const std::string& phone,
            const std::string& password, double balance);

    /** 将快递员序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 反序列化一条快递员记录。 */
    static bool fromRecord(const std::string& line, Courier& courier);
};

/**
 * 物流公司管理员。
 */
class Admin {
private:
    /** 唯一管理员用户名。 */
    std::string username_;

    /** 管理员姓名。 */
    std::string name_;

    /** 教学实验中使用的明文密码。 */
    std::string password_;

    /** 公司账户余额。 */
    double balance_;

public:
    /** 创建空管理员对象。 */
    Admin();

    /** 使用全部必需字段创建管理员。 */
    Admin(const std::string& username, const std::string& name,
          const std::string& password, double balance);

    /** 返回管理员用户名。 */
    const std::string& username() const;

    /** 返回管理员姓名。 */
    const std::string& name() const;

    /** 返回管理员账户余额。 */
    double balance() const;

    /** 检查给定密码是否匹配。 */
    bool checkPassword(const std::string& password) const;

    /** 向管理员账户入账。 */
    void deposit(double amount);

    /** 可行时从管理员账户扣款。 */
    bool withdraw(double amount);

    /** 将管理员序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 反序列化一条管理员记录。 */
    static bool fromRecord(const std::string& line, Admin& admin);
};

/**
 * 用于多态计费的抽象物品基类。
 */
class Item {
protected:
    /** 用户输入的物品描述。 */
    std::string description_;

    /** 数量值，具体含义由派生类解释。 */
    double quantity_;

public:
    /** 使用描述和数量创建物品。 */
    Item(const std::string& description, double quantity);

    /** 通过基类指针销毁派生物品对象。 */
    virtual ~Item();

    /** 返回用户输入的物品描述。 */
    const std::string& description() const;

    /** 返回数量值。 */
    double quantity() const;

    /** 按派生类规则计算快递费用。 */
    /*
     * 纯虚函数：Item 不知道具体价格公式，只规定“所有物品都必须能计算价格”。
     * 业务层通过 Item* 或 unique_ptr<Item> 调用 getPrice() 时发生动态绑定。
     */
    virtual double getPrice() const = 0;

    /** 返回持久化类型文本。 */
    virtual std::string typeText() const = 0;

    /** 返回显示用单位文本。 */
    virtual std::string unitText() const = 0;
};

/**
 * 易碎品，按 8 元/kg 计费。
 */
class FragileItem : public Item {
public:
    /** 创建易碎品对象。 */
    FragileItem(const std::string& description, double kilograms);

    /** 计算易碎品费用。 */
    double getPrice() const override;

    /** 返回持久化类型文本。 */
    std::string typeText() const override;

    /** 返回显示单位。 */
    std::string unitText() const override;
};

/**
 * 图书，按 2 元/本计费。
 */
class BookItem : public Item {
public:
    /** 创建图书物品对象。 */
    BookItem(const std::string& description, double count);

    /** 计算图书费用。 */
    double getPrice() const override;

    /** 返回持久化类型文本。 */
    std::string typeText() const override;

    /** 返回显示单位。 */
    std::string unitText() const override;
};

/**
 * 普通快递，按 5 元/kg 计费。
 */
class NormalItem : public Item {
public:
    /** 创建普通快递物品对象。 */
    NormalItem(const std::string& description, double kilograms);

    /** 计算普通快递费用。 */
    double getPrice() const override;

    /** 返回持久化类型文本。 */
    std::string typeText() const override;

    /** 返回显示单位。 */
    std::string unitText() const override;
};

/**
 * 根据类型文本和输入数量创建具体物品派生类。
 */
class ItemFactory {
public:
    /** 为给定类型创建具体物品对象。 */
    static std::unique_ptr<Item> create(const std::string& typeText,
                                        const std::string& description,
                                        double quantity);

    /** 将物品类型菜单编号转换为持久化类型文本。 */
    static std::string typeFromChoice(int choice);
};

/**
 * 表示实验二中的一个快递订单。
 */
class Parcel {
private:
    /** 唯一快递单号。 */
    std::string id_;

    /** 用户提交快递的时间。 */
    std::string sendTime_;

    /** 快递员揽收时间。 */
    std::string pickupTime_;

    /** 收件人签收时间。 */
    std::string receiveTime_;

    /** 发件人用户名。 */
    std::string sender_;

    /** 收件人用户名。 */
    std::string receiver_;

    /** 当前配送状态。 */
    ParcelStatus status_;

    /** 物品描述。 */
    std::string description_;

    /** 持久化物品类型文本。 */
    std::string itemType_;

    /** 物品数量。 */
    double quantity_;

    /** 计算得到的快递费用。 */
    double fee_;

    /** 已分配快递员用户名；分配前为空。 */
    std::string courier_;

public:
    /** 创建空快递对象。 */
    Parcel();

    /** 使用全部持久化字段创建快递。 */
    Parcel(const std::string& id, const std::string& sendTime, const std::string& pickupTime,
           const std::string& receiveTime, const std::string& sender, const std::string& receiver,
           ParcelStatus status, const std::string& description, const std::string& itemType,
           double quantity, double fee, const std::string& courier);

    /** 返回快递单号。 */
    const std::string& id() const;

    /** 返回寄送时间。 */
    const std::string& sendTime() const;

    /** 返回揽收时间。 */
    const std::string& pickupTime() const;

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

    /** 返回物品类型。 */
    const std::string& itemType() const;

    /** 返回物品数量。 */
    double quantity() const;

    /** 返回快递费用。 */
    double fee() const;

    /** 返回已分配快递员用户名。 */
    const std::string& courier() const;

    /** 返回该快递是否等待分配或揽收。 */
    bool isPendingPickup() const;

    /** 返回该快递是否等待收件人签收。 */
    bool isPendingSign() const;

    /** 将该待揽收快递分配给快递员。 */
    bool assignCourier(const std::string& courier);

    /** 将快递标记为已由分配快递员揽收。 */
    bool pickupBy(const std::string& courier, const std::string& pickupTime);

    /** 将快递标记为已由收件人签收。 */
    bool sign(const std::string& receiveTime);

    /** 判断该快递是否匹配查询筛选条件。 */
    bool matches(const QueryCondition& condition) const;

    /** 将快递序列化为一行文件记录。 */
    std::string toRecord() const;

    /** 反序列化一条快递记录。 */
    static bool fromRecord(const std::string& line, Parcel& parcel);

    /** 将状态枚举转换为持久化文本。 */
    static std::string statusToText(ParcelStatus status);

    /** 将持久化文本转换为状态枚举。 */
    static bool statusFromText(const std::string& text, ParcelStatus& status);
};

/**
 * 持有实验二所有持久化对象。
 */
class DataStore {
private:
    /** 数据文件所在目录。 */
    std::string dataDir_;

    /** 已加载用户集合。 */
    std::vector<User> users_;

    /** 已加载管理员集合。 */
    std::vector<Admin> admins_;

    /** 已加载快递员集合。 */
    std::vector<Courier> couriers_;

    /** 已加载快递集合。 */
    std::vector<Parcel> parcels_;

    /** 构造数据目录下的文件路径。 */
    std::string pathOf(const std::string& fileName) const;

    /** 确保数据目录存在。 */
    void ensureDataDir() const;

public:
    /** 创建以指定数据目录为根的数据仓库。 */
    explicit DataStore(const std::string& dataDir);

    /** 加载所有持久化集合。 */
    bool load();

    /** 保存所有集合。 */
    bool saveAll() const;

    /** 返回所有用户。 */
    const std::vector<User>& users() const;

    /** 返回所有管理员。 */
    const std::vector<Admin>& admins() const;

    /** 返回所有快递员。 */
    const std::vector<Courier>& couriers() const;

    /** 返回所有快递。 */
    const std::vector<Parcel>& parcels() const;

    /** 查找可修改用户。 */
    User* findUser(const std::string& username);

    /** 查找只读用户。 */
    const User* findUser(const std::string& username) const;

    /** 查找可修改管理员。 */
    Admin* findAdmin(const std::string& username);

    /** 查找只读管理员。 */
    const Admin* findAdmin(const std::string& username) const;

    /** 查找可修改快递员。 */
    Courier* findCourier(const std::string& username);

    /** 查找只读快递员。 */
    const Courier* findCourier(const std::string& username) const;

    /** 检查普通用户和快递员账号中是否已有相同手机号。 */
    bool accountPhoneExists(const std::string& phone) const;

    /** 查找可修改快递。 */
    Parcel* findParcel(const std::string& parcelId);

    /** 添加用户。 */
    void addUser(const User& user);

    /** 添加快递员。 */
    void addCourier(const Courier& courier);

    /** 添加快递。 */
    void addParcel(const Parcel& parcel);

    /** 按用户名删除快递员。 */
    bool removeCourier(const std::string& username);

    /** 返回下一个快递序号。 */
    int nextParcelSequence() const;
};

/**
 * 实现实验二业务规则。
 */
class LogisticsSystem {
private:
    /** 基于文件的数据存储。 */
    /*
     * LogisticsSystem 和 DataStore 是组合关系：
     * 业务系统拥有数据仓库对象，调用它完成读写；DataStore 不负责判断业务权限和状态。
     */
    DataStore store_;

    /** 返回默认管理员账户。 */
    Admin* defaultAdmin();

    /** 返回只读默认管理员账户。 */
    const Admin* defaultAdmin() const;

public:
    /** 使用数据目录创建系统。 */
    explicit LogisticsSystem(const std::string& dataDir);

    /** 加载持久化数据。 */
    bool initialize();

    /** 注册普通用户。 */
    bool registerUser(const std::string& username, const std::string& name, const std::string& phone,
                      const std::string& password, const std::string& address, std::string& message);

    /** 认证普通用户。 */
    bool loginUser(const std::string& username, const std::string& password, std::string& message) const;

    /** 认证快递员。 */
    bool loginCourier(const std::string& username, const std::string& password, std::string& message) const;

    /** 认证管理员。 */
    bool loginAdmin(const std::string& username, const std::string& password, std::string& message) const;

    /** 修改普通用户密码。 */
    bool changeUserPassword(const std::string& username, const std::string& oldPassword,
                            const std::string& newPassword, std::string& message);

    /** 为普通用户充值。 */
    bool rechargeUser(const std::string& username, double amount, std::string& message);

    /** 添加快递员账户。 */
    bool addCourier(const std::string& username, const std::string& name, const std::string& phone,
                    const std::string& password, std::string& message);

    /** 在没有未完成任务依赖时删除快递员。 */
    bool deleteCourier(const std::string& username, std::string& message);

    /** 发送快递，并按物品类型向发件人计费。 */
    bool sendParcel(const std::string& sender, const std::string& receiver,
                    const std::string& description, const std::string& itemType, double quantity,
                    std::string& parcelId, std::string& message);

    /** 将待揽收快递分配给快递员。 */
    bool assignCourier(const std::string& parcelId, const std::string& courierUsername, std::string& message);

    /** 让快递员揽收一个或多个已分配快递。 */
    bool pickupParcels(const std::string& courierUsername, const std::vector<std::string>& parcelIds,
                       std::string& message);

    /** 让收件人签收一个或多个快递。 */
    bool signParcels(const std::string& receiver, const std::vector<std::string>& parcelIds,
                     std::string& message);

    /** 返回指定收件人的待签收快递。 */
    std::vector<Parcel> pendingSignParcelsFor(const std::string& username) const;

    /** 返回分配给指定快递员的待揽收快递。 */
    std::vector<Parcel> pendingPickupParcelsForCourier(const std::string& courierUsername) const;

    /** 查询某用户可见的快递。 */
    std::vector<Parcel> searchUserParcels(const std::string& username, bool sent,
                                          const QueryCondition& condition) const;

    /** 查询分配给某快递员的快递。 */
    std::vector<Parcel> searchCourierParcels(const std::string& courierUsername,
                                             const QueryCondition& condition) const;

    /** 查询所有快递，供管理员使用。 */
    std::vector<Parcel> searchAllParcels(const QueryCondition& condition) const;

    /** 返回所有用户。 */
    const std::vector<User>& users() const;

    /** 返回所有快递员。 */
    const std::vector<Courier>& couriers() const;

    /** 返回所有管理员。 */
    const std::vector<Admin>& admins() const;

    /** 返回用户余额；用户不存在时返回 -1。 */
    double userBalanceOf(const std::string& username) const;

    /** 返回快递员余额；快递员不存在时返回 -1。 */
    double courierBalanceOf(const std::string& username) const;

    /** 保存当前数据。 */
    bool save() const;
};

/**
 * 实验二控制台界面。
 */
class ConsoleApp {
private:
    /** 菜单使用的业务系统。 */
    LogisticsSystem system_;

    /** 从标准输入读取一行。 */
    std::string readLine(const std::string& prompt) const;

    /** 配置 Windows 控制台以显示 UTF-8 中文。 */
    void configureConsoleEncoding() const;

    /** 从标准输入读取一个数字。 */
    double readNumber(const std::string& prompt) const;

    /** 从标准输入读取一个整数选项。 */
    int readChoice(const std::string& prompt) const;

    /** 读取用空格分隔的快递单号。 */
    std::vector<std::string> readIds(const std::string& prompt) const;

    /** 读取可选查询筛选条件。 */
    QueryCondition readQueryCondition(bool includeStatus) const;

    /** 打印一个快递。 */
    void printParcel(const Parcel& parcel) const;

    /** 将快递状态转换为中文界面文本。 */
    std::string statusText(ParcelStatus status) const;

    /** 将物品类型转换为中文界面文本。 */
    std::string itemTypeText(const std::string& itemType) const;

    /** 打印快递列表。 */
    void printParcels(const std::vector<Parcel>& parcels) const;

    /** 处理用户注册。 */
    void registerUser();

    /** 处理普通用户登录。 */
    void loginUser();

    /** 处理快递员登录。 */
    void loginCourier();

    /** 处理管理员登录。 */
    void loginAdmin();

    /** 运行普通用户菜单。 */
    void userMenu(const std::string& username);

    /** 运行快递员菜单。 */
    void courierMenu(const std::string& username);

    /** 运行管理员菜单。 */
    void adminMenu(const std::string& username);

public:
    /** 使用数据目录创建应用。 */
    explicit ConsoleApp(const std::string& dataDir);

    /** 运行菜单循环。 */
    int run();
};

} // 命名空间 experiment2

#endif
