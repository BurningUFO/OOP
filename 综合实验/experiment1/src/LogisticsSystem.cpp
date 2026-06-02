#include "LogisticsSystem.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <cmath>
#include <cctype>
#include <sstream>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace experiment1 {

/*
 * 实验一实现文件说明：
 *
 * 这个文件集中实现头文件中声明的类成员函数。验收时要能说明：
 * 1. TextCodec 和 Clock 是工具类，用静态成员函数避免写全局函数，符合“除 main 外不写非类成员函数”的要求。
 * 2. DataStore 只负责数据持久化，不直接处理扣费、签收等业务规则。
 * 3. LogisticsSystem 是业务层，所有余额变化和状态变化都在这里统一完成。
 * 4. ConsoleApp 是界面层，负责读取菜单输入和打印结果，不直接修改数据文件。
 */

std::string TextCodec::sanitize(const std::string& value) {
    std::string result = value;
    // 替换保留字符，保持按行存储格式稳定。
    for (char& ch : result) {
        if (ch == '|' || ch == '\n' || ch == '\r') {
            ch = ' ';
        }
    }
    return result;
}

std::vector<std::string> TextCodec::split(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    std::istringstream input(line);
    // 持久化文件使用简单的竖线分隔格式。
    while (std::getline(input, current, '|')) {
        fields.push_back(current);
    }
    return fields;
}

std::string TextCodec::join(const std::vector<std::string>& fields) {
    std::ostringstream output;
    // 合并记录前先清洗每个字段。
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            output << '|';
        }
        output << sanitize(fields[i]);
    }
    return output.str();
}

bool TextCodec::parseDouble(const std::string& value, double& result) {
    std::istringstream input(value);
    input >> result;
    input >> std::ws;
    // 拒绝尾部非空白字符，避免非法金额被误判为合法。
    return !input.fail() && input.eof();
}

std::string TextCodec::formatMoney(double value) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(2) << value;
    return output.str();
}

bool TextCodec::isSkippableLine(const std::string& line) {
    for (char ch : line) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            return ch == '#';
        }
    }
    return true;
}

bool TextCodec::containsIgnoreCase(const std::string& text, const std::string& keyword) {
    if (keyword.empty()) {
        return true;
    }
    std::string loweredText;
    std::string loweredKeyword;
    for (char ch : text) {
        loweredText.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    for (char ch : keyword) {
        loweredKeyword.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return loweredText.find(loweredKeyword) != std::string::npos;
}

bool TextCodec::isValidPhone(const std::string& phone) {
    if (phone.size() < 5 || phone.size() > 20) {
        return false;
    }
    bool hasDigit = false;
    for (char ch : phone) {
        unsigned char value = static_cast<unsigned char>(ch);
        if (std::isdigit(value)) {
            hasDigit = true;
        } else if (ch != '+' && ch != '-' && ch != ' ') {
            return false;
        }
    }
    return hasDigit;
}

std::string TextCodec::normalizePhone(const std::string& phone) {
    std::string normalized;
    for (char ch : phone) {
        if (ch != '-' && ch != ' ') {
            normalized.push_back(ch);
        }
    }
    return normalized;
}

bool TextCodec::isValidPassword(const std::string& password) {
    return password.size() >= 4 && password.size() <= 32;
}

bool TextCodec::isValidAmount(double amount) {
    return std::isfinite(amount) && amount > 0.0 && amount <= 1000000.0;
}

bool TextCodec::isValidText(const std::string& value, std::size_t maxLength) {
    return !value.empty() && value.size() <= maxLength;
}

std::string Clock::now() {
    auto current = std::chrono::system_clock::now();
    std::time_t raw = std::chrono::system_clock::to_time_t(current);
    std::tm localTime {};
#ifdef _WIN32
    localtime_s(&localTime, &raw);
#else
    localtime_r(&raw, &localTime);
#endif
    std::ostringstream output;
    // 使用稳定且可排序的文本时间格式，便于按日期子串查询。
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return output.str();
}

std::string Clock::parcelId(int sequence) {
    auto current = std::chrono::system_clock::now();
    std::time_t raw = std::chrono::system_clock::to_time_t(current);
    std::tm localTime {};
#ifdef _WIN32
    localtime_s(&localTime, &raw);
#else
    localtime_r(&raw, &localTime);
#endif
    std::ostringstream output;
    // 序号后缀用于保证当前持久化数据集内的单号唯一。
    output << "E1" << std::put_time(&localTime, "%Y%m%d") << std::setw(6)
           << std::setfill('0') << sequence;
    return output.str();
}

QueryCondition::QueryCondition() = default;

void QueryCondition::setSender(const std::string& sender) {
    sender_ = sender;
}

void QueryCondition::setReceiver(const std::string& receiver) {
    receiver_ = receiver;
}

void QueryCondition::setTimeText(const std::string& timeText) {
    timeText_ = timeText;
}

void QueryCondition::setParcelId(const std::string& parcelId) {
    parcelId_ = parcelId;
}

void QueryCondition::setKeyword(const std::string& keyword) {
    keyword_ = keyword;
}

const std::string& QueryCondition::sender() const {
    return sender_;
}

const std::string& QueryCondition::receiver() const {
    return receiver_;
}

const std::string& QueryCondition::timeText() const {
    return timeText_;
}

const std::string& QueryCondition::parcelId() const {
    return parcelId_;
}

const std::string& QueryCondition::keyword() const {
    return keyword_;
}

User::User() : balance_(0.0) {}

User::User(const std::string& username, const std::string& name, const std::string& phone,
           const std::string& password, double balance, const std::string& address)
    : username_(username), name_(name), phone_(phone), password_(password),
      balance_(balance), address_(address) {}

const std::string& User::username() const {
    return username_;
}

const std::string& User::name() const {
    return name_;
}

const std::string& User::phone() const {
    return phone_;
}

const std::string& User::address() const {
    return address_;
}

double User::balance() const {
    return balance_;
}

bool User::checkPassword(const std::string& password) const {
    return password_ == password;
}

void User::changePassword(const std::string& newPassword) {
    password_ = newPassword;
}

void User::deposit(double amount) {
    balance_ += amount;
}

bool User::withdraw(double amount) {
    if (balance_ < amount) {
        return false;
    }
    balance_ -= amount;
    return true;
}

std::string User::toRecord() const {
    return TextCodec::join({username_, name_, phone_, password_,
                            TextCodec::formatMoney(balance_), address_});
}

bool User::fromRecord(const std::string& line, User& user) {
    std::vector<std::string> fields = TextCodec::split(line);
    if (fields.size() != 6) {
        return false;
    }
    double balance = 0.0;
    if (!TextCodec::parseDouble(fields[4], balance)) {
        return false;
    }
    user = User(fields[0], fields[1], fields[2], fields[3], balance, fields[5]);
    return true;
}

Admin::Admin() : balance_(0.0) {}

Admin::Admin(const std::string& username, const std::string& name,
             const std::string& password, double balance)
    : username_(username), name_(name), password_(password), balance_(balance) {}

const std::string& Admin::username() const {
    return username_;
}

const std::string& Admin::name() const {
    return name_;
}

double Admin::balance() const {
    return balance_;
}

bool Admin::checkPassword(const std::string& password) const {
    return password_ == password;
}

void Admin::deposit(double amount) {
    balance_ += amount;
}

std::string Admin::toRecord() const {
    return TextCodec::join({username_, name_, password_, TextCodec::formatMoney(balance_)});
}

bool Admin::fromRecord(const std::string& line, Admin& admin) {
    std::vector<std::string> fields = TextCodec::split(line);
    if (fields.size() != 4) {
        return false;
    }
    double balance = 0.0;
    if (!TextCodec::parseDouble(fields[3], balance)) {
        return false;
    }
    admin = Admin(fields[0], fields[1], fields[2], balance);
    return true;
}

Parcel::Parcel() : status_(ParcelStatus::PendingSign) {}

Parcel::Parcel(const std::string& id, const std::string& sendTime, const std::string& receiveTime,
               const std::string& sender, const std::string& receiver,
               ParcelStatus status, const std::string& description)
    : id_(id), sendTime_(sendTime), receiveTime_(receiveTime), sender_(sender),
      receiver_(receiver), status_(status), description_(description) {}

const std::string& Parcel::id() const {
    return id_;
}

const std::string& Parcel::sendTime() const {
    return sendTime_;
}

const std::string& Parcel::receiveTime() const {
    return receiveTime_;
}

const std::string& Parcel::sender() const {
    return sender_;
}

const std::string& Parcel::receiver() const {
    return receiver_;
}

ParcelStatus Parcel::status() const {
    return status_;
}

const std::string& Parcel::description() const {
    return description_;
}

bool Parcel::isPendingSign() const {
    return status_ == ParcelStatus::PendingSign;
}

bool Parcel::sign(const std::string& receiveTime) {
    if (status_ != ParcelStatus::PendingSign) {
        return false;
    }
    // 签收会结束投递任务，并保存实际签收时间。
    status_ = ParcelStatus::Signed;
    receiveTime_ = receiveTime;
    return true;
}

bool Parcel::matches(const QueryCondition& condition) const {
    if (!TextCodec::containsIgnoreCase(sender_, condition.sender())) {
        return false;
    }
    if (!TextCodec::containsIgnoreCase(receiver_, condition.receiver())) {
        return false;
    }
    if (!TextCodec::containsIgnoreCase(id_, condition.parcelId())) {
        return false;
    }
    if (!condition.timeText().empty()) {
        bool inSendTime = TextCodec::containsIgnoreCase(sendTime_, condition.timeText());
        bool inReceiveTime = TextCodec::containsIgnoreCase(receiveTime_, condition.timeText());
        if (!inSendTime && !inReceiveTime) {
            return false;
        }
    }
    if (!condition.keyword().empty()) {
        bool inId = TextCodec::containsIgnoreCase(id_, condition.keyword());
        bool inSender = TextCodec::containsIgnoreCase(sender_, condition.keyword());
        bool inReceiver = TextCodec::containsIgnoreCase(receiver_, condition.keyword());
        bool inSendTime = TextCodec::containsIgnoreCase(sendTime_, condition.keyword());
        bool inReceiveTime = TextCodec::containsIgnoreCase(receiveTime_, condition.keyword());
        bool inDescription = TextCodec::containsIgnoreCase(description_, condition.keyword());
        bool inStatus = TextCodec::containsIgnoreCase(statusToText(status_), condition.keyword());
        if (!inId && !inSender && !inReceiver && !inSendTime && !inReceiveTime && !inDescription && !inStatus) {
            return false;
        }
    }
    return true;
}

std::string Parcel::toRecord() const {
    return TextCodec::join({id_, sendTime_, receiveTime_, sender_, receiver_,
                            statusToText(status_), description_});
}

bool Parcel::fromRecord(const std::string& line, Parcel& parcel) {
    std::vector<std::string> fields = TextCodec::split(line);
    if (fields.size() != 7) {
        return false;
    }
    ParcelStatus status = ParcelStatus::PendingSign;
    if (!statusFromText(fields[5], status)) {
        return false;
    }
    parcel = Parcel(fields[0], fields[1], fields[2], fields[3], fields[4], status, fields[6]);
    return true;
}

std::string Parcel::statusToText(ParcelStatus status) {
    if (status == ParcelStatus::Signed) {
        return "SIGNED";
    }
    return "PENDING_SIGN";
}

bool Parcel::statusFromText(const std::string& text, ParcelStatus& status) {
    if (text == "PENDING_SIGN") {
        status = ParcelStatus::PendingSign;
        return true;
    }
    if (text == "SIGNED") {
        status = ParcelStatus::Signed;
        return true;
    }
    return false;
}

DataStore::DataStore(const std::string& dataDir) : dataDir_(dataDir) {}

std::string DataStore::pathOf(const std::string& fileName) const {
    if (dataDir_.empty()) {
        return fileName;
    }
    char last = dataDir_[dataDir_.size() - 1];
    if (last == '/' || last == '\\') {
        return dataDir_ + fileName;
    }
    return dataDir_ + "/" + fileName;
}

bool DataStore::load() {
#ifdef _WIN32
    _mkdir(dataDir_.c_str());
#else
    mkdir(dataDir_.c_str(), 0755);
#endif
    // 每次加载前先清空内存容器，避免重复调用 load 时数据叠加。
    users_.clear();
    admins_.clear();
    parcels_.clear();

    {
        std::ifstream input(pathOf("users.txt"));
        std::string line;
        // 遇到格式错误的行时跳过该行，而不是中断整个加载流程。
        while (std::getline(input, line)) {
            User user;
            if (!TextCodec::isSkippableLine(line) && User::fromRecord(line, user)) {
                users_.push_back(user);
            }
        }
    }
    {
        std::ifstream input(pathOf("admins.txt"));
        std::string line;
        while (std::getline(input, line)) {
            Admin admin;
            if (!TextCodec::isSkippableLine(line) && Admin::fromRecord(line, admin)) {
                admins_.push_back(admin);
            }
        }
    }
    {
        std::ifstream input(pathOf("parcels.txt"));
        std::string line;
        while (std::getline(input, line)) {
            Parcel parcel;
            if (!TextCodec::isSkippableLine(line) && Parcel::fromRecord(line, parcel)) {
                parcels_.push_back(parcel);
            }
        }
    }
    // 默认管理员是系统运行的基础账户：发件费用需要转入该账户。
    // 如果文件不存在或被删除，程序会自动补齐，保证后续扣费入账可执行。
    if (findAdmin("admin") == nullptr) {
        admins_.push_back(Admin("admin", "LogisticsAdmin", "admin123", 0.0));
    }
    return saveAll();
}

bool DataStore::saveAll() const {
#ifdef _WIN32
    _mkdir(dataDir_.c_str());
#else
    mkdir(dataDir_.c_str(), 0755);
#endif
    {
        std::ofstream output(pathOf("users.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# users.txt - 用户信息表\n";
        output << "# 字段: username|name|phone|password|balance|address\n";
        // 范围 for 中使用 const 引用，避免复制 User 对象，也保证不会修改容器元素。
        for (const User& user : users_) {
            output << user.toRecord() << '\n';
        }
    }
    {
        std::ofstream output(pathOf("admins.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# admins.txt - 管理员信息表\n";
        output << "# 字段: username|name|password|balance\n";
        for (const Admin& admin : admins_) {
            output << admin.toRecord() << '\n';
        }
    }
    {
        std::ofstream output(pathOf("parcels.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# parcels.txt - 快递信息表\n";
        output << "# 字段: id|sendTime|receiveTime|sender|receiver|status|description\n";
        for (const Parcel& parcel : parcels_) {
            output << parcel.toRecord() << '\n';
        }
    }
    return true;
}

const std::vector<User>& DataStore::users() const {
    return users_;
}

const std::vector<Admin>& DataStore::admins() const {
    return admins_;
}

const std::vector<Parcel>& DataStore::parcels() const {
    return parcels_;
}

User* DataStore::findUser(const std::string& username) {
    for (User& user : users_) {
        if (user.username() == username) {
            return &user;
        }
    }
    return nullptr;
}

const User* DataStore::findUser(const std::string& username) const {
    for (const User& user : users_) {
        if (user.username() == username) {
            return &user;
        }
    }
    return nullptr;
}

const User* DataStore::findUserByPhone(const std::string& phone) const {
    std::string normalizedPhone = TextCodec::normalizePhone(phone);
    for (const User& user : users_) {
        if (TextCodec::normalizePhone(user.phone()) == normalizedPhone) {
            return &user;
        }
    }
    return nullptr;
}

Admin* DataStore::findAdmin(const std::string& username) {
    for (Admin& admin : admins_) {
        if (admin.username() == username) {
            return &admin;
        }
    }
    return nullptr;
}

const Admin* DataStore::findAdmin(const std::string& username) const {
    for (const Admin& admin : admins_) {
        if (admin.username() == username) {
            return &admin;
        }
    }
    return nullptr;
}

Parcel* DataStore::findParcel(const std::string& parcelId) {
    for (Parcel& parcel : parcels_) {
        if (parcel.id() == parcelId) {
            return &parcel;
        }
    }
    return nullptr;
}

void DataStore::addUser(const User& user) {
    users_.push_back(user);
}

void DataStore::addParcel(const Parcel& parcel) {
    parcels_.push_back(parcel);
}

int DataStore::nextParcelSequence() const {
    return static_cast<int>(parcels_.size()) + 1;
}

LogisticsSystem::LogisticsSystem(const std::string& dataDir) : store_(dataDir) {}

bool LogisticsSystem::initialize() {
    return store_.load();
}

bool LogisticsSystem::registerUser(const std::string& username, const std::string& name,
                                   const std::string& phone, const std::string& password,
                                   const std::string& address, std::string& message) {
    if (username.empty() || name.empty() || phone.empty() || password.empty() || address.empty()) {
        message = "注册信息不能为空。";
        return false;
    }
    if (!TextCodec::isValidText(username, 32) || !TextCodec::isValidText(name, 32) ||
        !TextCodec::isValidText(address, 120)) {
        message = "用户名、姓名或地址长度不合法。";
        return false;
    }
    if (!TextCodec::isValidPhone(phone)) {
        message = "电话格式不合法，应为 5-20 位数字，可包含 +、- 或空格。";
        return false;
    }
    if (!TextCodec::isValidPassword(password)) {
        message = "密码长度应为 4-32 位。";
        return false;
    }
    // 用户名是登录身份的唯一标识，普通用户和管理员之间也不能重名。
    if (store_.findUser(username) != nullptr || store_.findAdmin(username) != nullptr) {
        message = "用户名已存在。";
        return false;
    }
    if (store_.findUserByPhone(phone) != nullptr) {
        message = "手机号已被其他用户绑定。";
        return false;
    }
    // 新用户初始余额为 0，登录后可自行充值。
    store_.addUser(User(username, name, phone, password, 0.0, address));
    if (!store_.saveAll()) {
        message = "保存用户数据失败。";
        return false;
    }
    message = "用户注册成功。";
    return true;
}

bool LogisticsSystem::loginUser(const std::string& username, const std::string& password,
                                std::string& message) const {
    const User* user = store_.findUser(username);
    if (user == nullptr || !user->checkPassword(password)) {
        message = "用户名或密码错误。";
        return false;
    }
    message = "用户登录成功。";
    return true;
}

bool LogisticsSystem::loginAdmin(const std::string& username, const std::string& password,
                                 std::string& message) const {
    const Admin* admin = store_.findAdmin(username);
    if (admin == nullptr || !admin->checkPassword(password)) {
        message = "管理员用户名或密码错误。";
        return false;
    }
    message = "管理员登录成功。";
    return true;
}

bool LogisticsSystem::changePassword(const std::string& username, const std::string& oldPassword,
                                     const std::string& newPassword, std::string& message) {
    User* user = store_.findUser(username);
    if (user == nullptr || !user->checkPassword(oldPassword)) {
        message = "原密码错误。";
        return false;
    }
    if (!TextCodec::isValidPassword(newPassword)) {
        message = "新密码长度应为 4-32 位。";
        return false;
    }
    // 所有校验通过后才保存新密码。
    user->changePassword(newPassword);
    if (!store_.saveAll()) {
        message = "保存密码失败。";
        return false;
    }
    message = "密码修改成功。";
    return true;
}

bool LogisticsSystem::recharge(const std::string& username, double amount, std::string& message) {
    User* user = store_.findUser(username);
    if (user == nullptr) {
        message = "用户不存在。";
        return false;
    }
    if (!TextCodec::isValidAmount(amount)) {
        message = "充值金额必须大于 0，且不能超过 1000000.00 元。";
        return false;
    }
    user->deposit(amount);
    if (!store_.saveAll()) {
        message = "保存充值结果失败。";
        return false;
    }
    message = "充值成功。";
    return true;
}

bool LogisticsSystem::sendParcel(const std::string& sender, const std::string& receiver,
                                 const std::string& description, std::string& parcelId,
                                 std::string& message) {
    /*
     * 实验一发送快递的核心业务规则：
     * 1. 校验发件人、收件人存在；
     * 2. 校验物品描述非空；
     * 3. 从发件人余额扣除固定费用 15 元；
     * 4. 将费用转入默认管理员账户；
     * 5. 创建快递记录，状态直接进入待签收 PENDING_SIGN；
     * 6. 保存到文本文件。
     *
     * 这里体现了“业务规则集中在业务类中”，菜单层不会直接改余额或改状态。
     */
    User* senderUser = store_.findUser(sender);
    const User* receiverUser = store_.findUser(receiver);
    Admin* admin = store_.findAdmin("admin");
    if (senderUser == nullptr) {
        message = "发件人不存在。";
        return false;
    }
    if (receiverUser == nullptr) {
        message = "收件人不存在。";
        return false;
    }
    if (!TextCodec::isValidText(description, 120)) {
        message = "物品描述不能为空，且不能超过 120 个字符。";
        return false;
    }
    // 题目一费用固定为 15 元，题目二开始才按物品类型多态计费。
    const double fee = 15.0;
    if (!senderUser->withdraw(fee)) {
        message = "余额不足，本阶段每件快递固定费用为 15.00 元。";
        return false;
    }
    if (admin != nullptr) {
        admin->deposit(fee);
    }
    // 实验一没有快递员揽收环节，所以新快递直接进入待签收状态。
    parcelId = Clock::parcelId(store_.nextParcelSequence());
    store_.addParcel(Parcel(parcelId, Clock::now(), "", sender, receiver,
                            ParcelStatus::PendingSign, description));
    if (!store_.saveAll()) {
        message = "保存快递信息失败。";
        return false;
    }
    message = "快递发送成功，15.00 元已转入管理员账户。";
    return true;
}

bool LogisticsSystem::signParcels(const std::string& receiver, const std::vector<std::string>& parcelIds,
                                  std::string& message) {
    /*
     * 签收逻辑的重点是“权限 + 状态”双重检查：
     * - parcel->receiver() == receiver：只能签收自己的快递；
     * - parcel->isPendingSign()：只有待签收状态才能签收，已签收不能重复签收。
     */
    if (parcelIds.empty()) {
        message = "未选择快递单号。";
        return false;
    }
    int signedCount = 0;
    for (const std::string& id : parcelIds) {
        Parcel* parcel = store_.findParcel(id);
        if (parcel != nullptr && parcel->receiver() == receiver && parcel->isPendingSign()) {
            // 每个选中的快递都要检查归属和状态。
            if (parcel->sign(Clock::now())) {
                ++signedCount;
            }
        }
    }
    if (signedCount == 0) {
        message = "没有可签收的所选快递。";
        return false;
    }
    if (!store_.saveAll()) {
        message = "保存签收结果失败。";
        return false;
    }
    message = "成功签收 " + std::to_string(signedCount) + " 件快递。";
    return true;
}

std::vector<Parcel> LogisticsSystem::searchUserParcels(const std::string& username, bool sent,
                                                       const QueryCondition& condition) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        // sent 为 true 查“我发出的”，为 false 查“我收到的”。
        bool owned = sent ? parcel.sender() == username : parcel.receiver() == username;
        if (owned && parcel.matches(condition)) {
            result.push_back(parcel);
        }
    }
    return result;
}

std::vector<Parcel> LogisticsSystem::searchAllParcels(const QueryCondition& condition) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.matches(condition)) {
            result.push_back(parcel);
        }
    }
    return result;
}

std::vector<Parcel> LogisticsSystem::pendingParcelsFor(const std::string& username) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.receiver() == username && parcel.isPendingSign()) {
            result.push_back(parcel);
        }
    }
    return result;
}

const std::vector<User>& LogisticsSystem::users() const {
    return store_.users();
}

const std::vector<Admin>& LogisticsSystem::admins() const {
    return store_.admins();
}

double LogisticsSystem::balanceOf(const std::string& username) const {
    const User* user = store_.findUser(username);
    if (user == nullptr) {
        return -1.0;
    }
    return user->balance();
}

bool LogisticsSystem::save() const {
    return store_.saveAll();
}

ConsoleApp::ConsoleApp(const std::string& dataDir) : system_(dataDir) {}

void ConsoleApp::configureConsoleEncoding() const {
#ifdef _WIN32
    // VS Code 和 cmd 可能以 GBK/ANSI 启动；输出中文前切换到 UTF-8。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

std::string ConsoleApp::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

double ConsoleApp::readAmount(const std::string& prompt) const {
    std::string text = readLine(prompt);
    double amount = 0.0;
    if (!TextCodec::parseDouble(text, amount)) {
        return -1.0;
    }
    return amount;
}

int ConsoleApp::readChoice(const std::string& prompt) const {
    std::string text = readLine(prompt);
    std::istringstream input(text);
    int choice = -1;
    input >> choice;
    return choice;
}

void ConsoleApp::printParcel(const Parcel& parcel) const {
    std::cout << "单号：" << parcel.id()
              << " | 发件人：" << parcel.sender()
              << " | 收件人：" << parcel.receiver()
              << " | 寄送时间：" << parcel.sendTime()
              << " | 签收时间：" << (parcel.receiveTime().empty() ? "未签收" : parcel.receiveTime())
              << " | 状态：" << statusText(parcel.status())
              << " | 描述：" << parcel.description() << '\n';
}

std::string ConsoleApp::statusText(ParcelStatus status) const {
    if (status == ParcelStatus::Signed) {
        return "已签收";
    }
    return "待签收";
}

void ConsoleApp::printParcels(const std::vector<Parcel>& parcels) const {
    if (parcels.empty()) {
        std::cout << "暂无快递记录。\n";
        return;
    }
    std::cout << "单号 | 发件人 | 收件人 | 寄送时间 | 签收时间 | 状态 | 描述\n";
    for (const Parcel& parcel : parcels) {
        printParcel(parcel);
    }
}

QueryCondition ConsoleApp::readQueryCondition() const {
    QueryCondition condition;
    // 输入为空表示不使用对应筛选条件。
    std::cout << "提示：所有筛选都支持模糊匹配；不确定填哪个时，可只填写综合关键词。\n";
    condition.setKeyword(readLine("综合关键词（可匹配单号/用户/时间/描述，留空表示不限）："));
    condition.setSender(readLine("发件人筛选（可输入部分用户名，留空表示不限）："));
    condition.setReceiver(readLine("收件人筛选（可输入部分用户名，留空表示不限）："));
    condition.setTimeText(readLine("时间关键词筛选（如 2026-05，留空表示不限）："));
    condition.setParcelId(readLine("快递单号筛选（可输入部分单号，留空表示不限）："));
    return condition;
}

void ConsoleApp::userMenu(const std::string& username) {
    // 用户菜单只负责收集输入并调用 LogisticsSystem，不直接操作 DataStore。
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统 - 用户端 ==========\n"
                  << "当前用户：" << username << "\n\n"
                  << "1. 修改密码\n"
                  << "2. 查询余额\n"
                  << "3. 充值余额\n"
                  << "4. 发送快递\n"
                  << "5. 查看待签收快递\n"
                  << "6. 签收快递\n"
                  << "7. 查询我发出的快递\n"
                  << "8. 查询我收到的快递\n"
                  << "0. 退出登录\n";
        int choice = readChoice("请选择：");
        std::string message;
        if (choice == 1) {
            std::string oldPassword = readLine("请输入原密码：");
            std::string newPassword = readLine("请输入新密码：");
            std::string confirmPassword = readLine("请再次输入新密码：");
            if (newPassword != confirmPassword) {
                std::cout << "[失败] 两次输入的新密码不一致。\n";
                continue;
            }
            std::cout << (system_.changePassword(username, oldPassword, newPassword, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 2) {
            std::cout << "当前余额：" << TextCodec::formatMoney(system_.balanceOf(username)) << " 元\n";
        } else if (choice == 3) {
            double amount = readAmount("请输入充值金额：");
            std::cout << (system_.recharge(username, amount, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 4) {
            std::string receiver = readLine("请输入收件人用户名：");
            std::string description = readLine("请输入物品描述：");
            std::string parcelId;
            bool ok = system_.sendParcel(username, receiver, description, parcelId, message);
            std::cout << (ok ? "[成功] " : "[失败] ") << message;
            if (ok) {
                std::cout << "\n快递单号：" << parcelId;
            }
            std::cout << '\n';
        } else if (choice == 5) {
            printParcels(system_.pendingParcelsFor(username));
        } else if (choice == 6) {
            std::string line = readLine("请输入要签收的快递单号，多个单号用空格分隔：");
            std::istringstream input(line);
            std::vector<std::string> ids;
            std::string id;
            while (input >> id) {
                ids.push_back(id);
            }
            if (!ids.empty()) {
                std::cout << "将签收以下快递：";
                for (const std::string& selectedId : ids) {
                    std::cout << selectedId << ' ';
                }
                if (readLine("\n确认签收？(Y/N)：") != "Y") {
                    std::cout << "已取消签收。\n";
                    continue;
                }
            }
            std::cout << (system_.signParcels(username, ids, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 7) {
            printParcels(system_.searchUserParcels(username, true, readQueryCondition()));
        } else if (choice == 8) {
            printParcels(system_.searchUserParcels(username, false, readQueryCondition()));
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
}

void ConsoleApp::adminMenu(const std::string& username) {
    // 管理员菜单体现权限区分：管理员可以查看全量用户和全量快递历史。
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统 - 管理员端 ==========\n"
                  << "当前管理员：" << username << "\n\n"
                  << "1. 查看所有用户\n"
                  << "2. 查看管理员账户余额\n"
                  << "3. 查询全部历史快递\n"
                  << "0. 退出登录\n";
        int choice = readChoice("请选择：");
        if (choice == 1) {
            std::cout << "用户名 | 姓名 | 电话 | 余额 | 地址\n";
            for (const User& user : system_.users()) {
                std::cout << "用户名：" << user.username()
                          << " | 姓名：" << user.name()
                          << " | 电话：" << user.phone()
                          << " | 余额：" << TextCodec::formatMoney(user.balance()) << " 元"
                          << " | 地址：" << user.address() << '\n';
            }
        } else if (choice == 2) {
            for (const Admin& admin : system_.admins()) {
                std::cout << "管理员：" << admin.username()
                          << " | 姓名：" << admin.name()
                          << " | 余额：" << TextCodec::formatMoney(admin.balance()) << " 元\n";
            }
        } else if (choice == 3) {
            printParcels(system_.searchAllParcels(readQueryCondition()));
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
}

void ConsoleApp::registerUser() {
    std::cout << "\n========== 新用户注册 ==========\n";
    std::string username = readLine("请输入用户名：");
    std::string name = readLine("请输入姓名：");
    std::string phone = readLine("请输入电话：");
    std::string password = readLine("请输入密码：");
    std::string confirmPassword = readLine("请再次输入密码：");
    if (password != confirmPassword) {
        std::cout << "[失败] 两次输入的密码不一致。\n";
        return;
    }
    std::string address = readLine("请输入地址：");
    std::string message;
    std::cout << (system_.registerUser(username, name, phone, password, address, message) ? "[成功] " : "[失败] ")
              << message << '\n';
}

void ConsoleApp::loginUser() {
    std::cout << "\n========== 用户登录 ==========\n";
    std::string username = readLine("请输入用户名：");
    std::string password = readLine("请输入密码：");
    std::string message;
    if (system_.loginUser(username, password, message)) {
        std::cout << "[成功] " << message << '\n';
        userMenu(username);
    } else {
        std::cout << "[失败] " << message << '\n';
    }
}

void ConsoleApp::loginAdmin() {
    std::cout << "\n========== 管理员登录 ==========\n";
    std::string username = readLine("请输入管理员用户名：");
    std::string password = readLine("请输入管理员密码：");
    std::string message;
    if (system_.loginAdmin(username, password, message)) {
        std::cout << "[成功] " << message << '\n';
        adminMenu(username);
    } else {
        std::cout << "[失败] " << message << '\n';
    }
}

int ConsoleApp::run() {
    configureConsoleEncoding();
    if (!system_.initialize()) {
        std::cout << "初始化数据文件失败。\n";
        return 1;
    }
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统（实验一）==========\n"
                  << "1. 新用户注册\n"
                  << "2. 用户登录\n"
                  << "3. 管理员登录\n"
                  << "0. 退出系统\n";
        int choice = readChoice("请选择：");
        if (choice == 1) {
            registerUser();
        } else if (choice == 2) {
            loginUser();
        } else if (choice == 3) {
            loginAdmin();
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
    system_.save();
    return 0;
}

} // 命名空间 experiment1
