#include "ServerSystem.hpp"

#include <chrono>
#include <ctime>
#include <cmath>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <thread>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace experiment3 {

/*
 * 实验三服务端实现说明：
 *
 * 该文件把实验二的核心业务迁移到服务端，并增加协议请求处理。
 * 验收时可按以下层次讲：
 * 1. DataStore：负责文本文件持久化；
 * 2. LogisticsService：负责身份校验、业务规则和请求分发；
 * 3. ServerApplication：负责监听端口、接收客户端连接和返回协议响应。
 */

std::string TextCodec::sanitize(const std::string& value) {
    std::string result = value;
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
    while (std::getline(input, current, '|')) {
        fields.push_back(current);
    }
    return fields;
}

std::string TextCodec::join(const std::vector<std::string>& fields) {
    std::ostringstream output;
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
    output << "E3" << std::put_time(&localTime, "%Y%m%d") << std::setw(6)
           << std::setfill('0') << sequence;
    return output.str();
}

AccountBase::AccountBase() : balance_(0.0) {}

AccountBase::AccountBase(const std::string& username, const std::string& name,
                         const std::string& phone, const std::string& password,
                         double balance)
    : username_(username), name_(name), phone_(phone), password_(password), balance_(balance) {}

AccountBase::~AccountBase() = default;

const std::string& AccountBase::username() const {
    return username_;
}

const std::string& AccountBase::name() const {
    return name_;
}

const std::string& AccountBase::phone() const {
    return phone_;
}

double AccountBase::balance() const {
    return balance_;
}

bool AccountBase::checkPassword(const std::string& password) const {
    return password_ == password;
}

void AccountBase::deposit(double amount) {
    balance_ += amount;
}

bool AccountBase::withdraw(double amount) {
    if (balance_ < amount) {
        return false;
    }
    balance_ -= amount;
    return true;
}

void AccountBase::changePassword(const std::string& newPassword) {
    password_ = newPassword;
}

User::User() = default;

User::User(const std::string& username, const std::string& name, const std::string& phone,
           const std::string& password, double balance, const std::string& address)
    : AccountBase(username, name, phone, password, balance), address_(address) {}

const std::string& User::address() const {
    return address_;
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

Courier::Courier() = default;

Courier::Courier(const std::string& username, const std::string& name,
                 const std::string& phone, const std::string& password, double balance)
    : AccountBase(username, name, phone, password, balance) {}

std::string Courier::toRecord() const {
    return TextCodec::join({username_, name_, phone_, password_, TextCodec::formatMoney(balance_)});
}

bool Courier::fromRecord(const std::string& line, Courier& courier) {
    std::vector<std::string> fields = TextCodec::split(line);
    if (fields.size() != 5) {
        return false;
    }
    double balance = 0.0;
    if (!TextCodec::parseDouble(fields[4], balance)) {
        return false;
    }
    courier = Courier(fields[0], fields[1], fields[2], fields[3], balance);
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

bool Admin::withdraw(double amount) {
    if (balance_ < amount) {
        return false;
    }
    balance_ -= amount;
    return true;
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

Item::Item(const std::string& description, double quantity)
    : description_(description), quantity_(quantity) {}

// 服务端同样保留实验二的抽象物品体系；virtual 析构保证通过 Item* 销毁派生对象安全。
Item::~Item() = default;

const std::string& Item::description() const {
    return description_;
}

double Item::quantity() const {
    return quantity_;
}

FragileItem::FragileItem(const std::string& description, double quantity)
    : Item(description, quantity) {}

// 易碎品：8 元/kg。
double FragileItem::getPrice() const {
    return quantity_ * 8.0;
}

std::string FragileItem::typeText() const {
    return "FRAGILE";
}

BookItem::BookItem(const std::string& description, double quantity)
    : Item(description, quantity) {}

// 图书：2 元/本。
double BookItem::getPrice() const {
    return quantity_ * 2.0;
}

std::string BookItem::typeText() const {
    return "BOOK";
}

NormalItem::NormalItem(const std::string& description, double quantity)
    : Item(description, quantity) {}

// 普通快递：5 元/kg。
double NormalItem::getPrice() const {
    return quantity_ * 5.0;
}

std::string NormalItem::typeText() const {
    return "NORMAL";
}

std::unique_ptr<Item> ItemFactory::create(const std::string& typeText,
                                          const std::string& description,
                                          double quantity) {
    // 服务端根据客户端协议字段 type 创建具体物品对象，后续通过 getPrice() 多态计费。
    if (typeText == "FRAGILE") {
        return std::unique_ptr<Item>(new FragileItem(description, quantity));
    }
    if (typeText == "BOOK") {
        return std::unique_ptr<Item>(new BookItem(description, quantity));
    }
    if (typeText == "NORMAL") {
        return std::unique_ptr<Item>(new NormalItem(description, quantity));
    }
    return std::unique_ptr<Item>();
}

Parcel::Parcel()
    : status_(ParcelStatus::PendingPickup), quantity_(0.0), fee_(0.0) {}

Parcel::Parcel(const std::string& id, const std::string& sendTime, const std::string& pickupTime,
               const std::string& receiveTime, const std::string& sender, const std::string& receiver,
               ParcelStatus status, const std::string& description, const std::string& itemType,
               double quantity, double fee, const std::string& courier)
    : id_(id), sendTime_(sendTime), pickupTime_(pickupTime), receiveTime_(receiveTime),
      sender_(sender), receiver_(receiver), status_(status), description_(description),
      itemType_(itemType), quantity_(quantity), fee_(fee), courier_(courier) {}

const std::string& Parcel::id() const {
    return id_;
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

const std::string& Parcel::courier() const {
    return courier_;
}

double Parcel::fee() const {
    return fee_;
}

bool Parcel::matches(const std::string& sender, const std::string& receiver,
                     const std::string& timeText, const std::string& parcelId,
                     const std::string& statusText) const {
    if (!TextCodec::containsIgnoreCase(sender_, sender)) {
        return false;
    }
    if (!TextCodec::containsIgnoreCase(receiver_, receiver)) {
        return false;
    }
    if (!TextCodec::containsIgnoreCase(id_, parcelId)) {
        return false;
    }
    if (!TextCodec::containsIgnoreCase(statusToText(status_), statusText)) {
        return false;
    }
    if (!timeText.empty()) {
        bool inSend = TextCodec::containsIgnoreCase(sendTime_, timeText);
        bool inPickup = TextCodec::containsIgnoreCase(pickupTime_, timeText);
        bool inReceive = TextCodec::containsIgnoreCase(receiveTime_, timeText);
        if (!inSend && !inPickup && !inReceive) {
            return false;
        }
    }
    return true;
}

bool Parcel::isPendingPickup() const {
    return status_ == ParcelStatus::PendingPickup;
}

bool Parcel::isPendingSign() const {
    return status_ == ParcelStatus::PendingSign;
}

bool Parcel::assignCourier(const std::string& courier) {
    if (courier.empty() || status_ != ParcelStatus::PendingPickup) {
        return false;
    }
    courier_ = courier;
    return true;
}

bool Parcel::pickupBy(const std::string& courier, const std::string& pickupTime) {
    if (status_ != ParcelStatus::PendingPickup || courier_ != courier) {
        return false;
    }
    status_ = ParcelStatus::PendingSign;
    pickupTime_ = pickupTime;
    return true;
}

bool Parcel::sign(const std::string& receiveTime) {
    if (status_ != ParcelStatus::PendingSign) {
        return false;
    }
    status_ = ParcelStatus::Signed;
    receiveTime_ = receiveTime;
    return true;
}

std::string Parcel::summary() const {
    std::ostringstream output;
    output << id_ << "," << sender_ << "->" << receiver_
           << ",courier=" << (courier_.empty() ? "-" : courier_)
           << ",status=" << statusToText(status_)
           << ",type=" << itemType_
           << ",quantity=" << TextCodec::formatMoney(quantity_)
           << ",fee=" << TextCodec::formatMoney(fee_)
           << ",send=" << sendTime_
           << ",pickup=" << (pickupTime_.empty() ? "-" : pickupTime_)
           << ",receive=" << (receiveTime_.empty() ? "-" : receiveTime_)
           << ",desc=" << description_;
    return output.str();
}

std::string Parcel::toRecord() const {
    return TextCodec::join({id_, sendTime_, pickupTime_, receiveTime_, sender_, receiver_,
                            statusToText(status_), description_, itemType_,
                            TextCodec::formatMoney(quantity_), TextCodec::formatMoney(fee_), courier_});
}

bool Parcel::fromRecord(const std::string& line, Parcel& parcel) {
    std::vector<std::string> fields = TextCodec::split(line);
    if (fields.size() != 12) {
        return false;
    }
    ParcelStatus status = ParcelStatus::PendingPickup;
    double quantity = 0.0;
    double fee = 0.0;
    if (!statusFromText(fields[6], status) ||
        !TextCodec::parseDouble(fields[9], quantity) ||
        !TextCodec::parseDouble(fields[10], fee)) {
        return false;
    }
    parcel = Parcel(fields[0], fields[1], fields[2], fields[3], fields[4], fields[5],
                    status, fields[7], fields[8], quantity, fee, fields[11]);
    return true;
}

std::string Parcel::statusToText(ParcelStatus status) {
    if (status == ParcelStatus::PendingPickup) {
        return "PENDING_PICKUP";
    }
    if (status == ParcelStatus::PendingSign) {
        return "PENDING_SIGN";
    }
    return "SIGNED";
}

bool Parcel::statusFromText(const std::string& text, ParcelStatus& status) {
    if (text == "PENDING_PICKUP") {
        status = ParcelStatus::PendingPickup;
        return true;
    }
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

void DataStore::ensureDataDir() const {
#ifdef _WIN32
    _mkdir(dataDir_.c_str());
#else
    mkdir(dataDir_.c_str(), 0755);
#endif
}

bool DataStore::load() {
    ensureDataDir();
    // 服务端启动时一次性加载全部数据到内存；业务处理后再 saveAll 写回文件。
    users_.clear();
    admins_.clear();
    couriers_.clear();
    parcels_.clear();
    {
        std::ifstream input(pathOf("users.txt"));
        std::string line;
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
        std::ifstream input(pathOf("couriers.txt"));
        std::string line;
        while (std::getline(input, line)) {
            Courier courier;
            if (!TextCodec::isSkippableLine(line) && Courier::fromRecord(line, courier)) {
                couriers_.push_back(courier);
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
    // 默认管理员用于收取费用和支付快递员分成，缺失时自动创建。
    if (findAdmin("admin") == nullptr) {
        admins_.push_back(Admin("admin", "LogisticsAdmin", "admin123", 0.0));
    }
    return saveAll();
}

bool DataStore::saveAll() const {
    ensureDataDir();
    {
        std::ofstream output(pathOf("users.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# users.txt - 用户信息表\n";
        output << "# 字段: username|name|phone|password|balance|address\n";
        // 保存时重新写完整文件。注：本教学实验未实现事务回滚，报告中已说明限制。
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
        std::ofstream output(pathOf("couriers.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# couriers.txt - 快递员信息表\n";
        output << "# 字段: username|name|phone|password|balance\n";
        for (const Courier& courier : couriers_) {
            output << courier.toRecord() << '\n';
        }
    }
    {
        std::ofstream output(pathOf("parcels.txt"), std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "# parcels.txt - 快递信息表\n";
        output << "# 字段: id|sendTime|pickupTime|receiveTime|sender|receiver|status|description|itemType|quantity|fee|courier\n";
        for (const Parcel& parcel : parcels_) {
            output << parcel.toRecord() << '\n';
        }
    }
    return true;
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

Courier* DataStore::findCourier(const std::string& username) {
    for (Courier& courier : couriers_) {
        if (courier.username() == username) {
            return &courier;
        }
    }
    return nullptr;
}

const Courier* DataStore::findCourier(const std::string& username) const {
    for (const Courier& courier : couriers_) {
        if (courier.username() == username) {
            return &courier;
        }
    }
    return nullptr;
}

bool DataStore::accountPhoneExists(const std::string& phone) const {
    std::string normalizedPhone = TextCodec::normalizePhone(phone);
    for (const User& user : users_) {
        if (TextCodec::normalizePhone(user.phone()) == normalizedPhone) {
            return true;
        }
    }
    for (const Courier& courier : couriers_) {
        if (TextCodec::normalizePhone(courier.phone()) == normalizedPhone) {
            return true;
        }
    }
    return false;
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

void DataStore::addCourier(const Courier& courier) {
    couriers_.push_back(courier);
}

void DataStore::addParcel(const Parcel& parcel) {
    parcels_.push_back(parcel);
}

bool DataStore::removeCourier(const std::string& username) {
    for (std::vector<Courier>::iterator it = couriers_.begin(); it != couriers_.end(); ++it) {
        if (it->username() == username) {
            couriers_.erase(it);
            return true;
        }
    }
    return false;
}

const std::vector<User>& DataStore::users() const {
    return users_;
}

const std::vector<Courier>& DataStore::couriers() const {
    return couriers_;
}

const std::vector<Parcel>& DataStore::parcels() const {
    return parcels_;
}

int DataStore::nextParcelSequence() const {
    return static_cast<int>(parcels_.size()) + 1;
}

SessionRecord::SessionRecord() = default;

SessionRecord::SessionRecord(const std::string& role, const std::string& username)
    : role_(role), username_(username) {}

const std::string& SessionRecord::role() const {
    return role_;
}

const std::string& SessionRecord::username() const {
    return username_;
}

LogisticsService::LogisticsService(const std::string& dataDir)
    : store_(dataDir), nextSessionSerial_(1) {}

Admin* LogisticsService::defaultAdmin() {
    return store_.findAdmin("admin");
}

bool LogisticsService::initialize() {
    return store_.load();
}

bool LogisticsService::verifyRole(const std::string& role, const std::string& username,
                                  const std::string& password, std::string& error) const {
    /*
     * 服务端权限校验：
     * 客户端菜单只是用户界面，不能作为安全边界；
     * 每个需要登录的请求优先携带 sessionId；服务端按会话角色重新验证。
     * 兼容旧测试客户端时也允许 authUser/authPassword 触发同样的角色校验。
     */
    if (role == "USER") {
        const User* user = store_.findUser(username);
        if (user != nullptr && user->checkPassword(password)) {
            return true;
        }
    } else if (role == "COURIER") {
        const Courier* courier = store_.findCourier(username);
        if (courier != nullptr && courier->checkPassword(password)) {
            return true;
        }
    } else if (role == "ADMIN") {
        const Admin* admin = store_.findAdmin(username);
        if (admin != nullptr && admin->checkPassword(password)) {
            return true;
        }
    }
    error = "身份、用户名或密码错误";
    return false;
}

std::string LogisticsService::createSessionId(const std::string& role, const std::string& username) {
    std::ostringstream output;
    output << role << "-" << username << "-" << Clock::now() << "-" << nextSessionSerial_++;
    std::string sessionId = TextCodec::sanitize(output.str());
    sessions_[sessionId] = SessionRecord(role, username);
    return sessionId;
}

bool LogisticsService::verifySession(const std::string& requiredRole, const ProtocolMessage& request,
                                     std::string& username, std::string& error) const {
    std::map<std::string, SessionRecord>::const_iterator it = sessions_.find(request.field("sessionId"));
    if (it != sessions_.end() && it->second.role() == requiredRole) {
        username = it->second.username();
        return true;
    }
    if (request.hasField("sessionId")) {
        error = "会话无效或身份不匹配";
        return false;
    }
    if (verifyRole(requiredRole, request.field("authUser"), request.field("authPassword"), error)) {
        username = request.field("authUser");
        return true;
    }
    return false;
}

ProtocolMessage LogisticsService::handleRegisterUser(const ProtocolMessage& request) {
    // 注册不需要登录，但仍要检查字段完整性和用户名唯一性。
    std::string username = request.field("username");
    std::string name = request.field("name");
    std::string phone = request.field("phone");
    std::string password = request.field("password");
    std::string address = request.field("address");
    if (username.empty() || name.empty() || phone.empty() || password.empty() || address.empty()) {
        return ProtocolCodec::error("BAD_REQUEST", "用户信息不能为空");
    }
    if (!TextCodec::isValidText(username, 32) || !TextCodec::isValidText(name, 32) ||
        !TextCodec::isValidText(address, 120)) {
        return ProtocolCodec::error("BAD_REQUEST", "用户名、姓名或地址长度不合法");
    }
    if (!TextCodec::isValidPhone(phone)) {
        return ProtocolCodec::error("BAD_REQUEST", "电话格式不合法");
    }
    if (!TextCodec::isValidPassword(password)) {
        return ProtocolCodec::error("BAD_REQUEST", "密码长度应为 4-32 位");
    }
    if (store_.findUser(username) != nullptr || store_.findCourier(username) != nullptr ||
        store_.findAdmin(username) != nullptr) {
        return ProtocolCodec::error("BAD_REQUEST", "用户名已存在");
    }
    if (store_.accountPhoneExists(phone)) {
        return ProtocolCodec::error("BAD_REQUEST", "手机号已被其他账号绑定");
    }
    store_.addUser(User(username, name, phone, password, 0.0, address));
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存用户信息失败");
    }
    return ProtocolCodec::ok("用户注册成功");
}

ProtocolMessage LogisticsService::handleAddCourier(const ProtocolMessage& request) {
    std::string authError;
    std::string adminUsername;
    // 添加快递员属于管理员权限，必须先认证 ADMIN。
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::string username = request.field("username");
    std::string name = request.field("name");
    std::string phone = request.field("phone");
    std::string password = request.field("password");
    if (username.empty() || name.empty() || phone.empty() || password.empty()) {
        return ProtocolCodec::error("BAD_REQUEST", "快递员信息不能为空");
    }
    if (!TextCodec::isValidText(username, 32) || !TextCodec::isValidText(name, 32)) {
        return ProtocolCodec::error("BAD_REQUEST", "快递员用户名或姓名长度不合法");
    }
    if (!TextCodec::isValidPhone(phone)) {
        return ProtocolCodec::error("BAD_REQUEST", "快递员电话格式不合法");
    }
    if (!TextCodec::isValidPassword(password)) {
        return ProtocolCodec::error("BAD_REQUEST", "快递员密码长度应为 4-32 位");
    }
    if (store_.findUser(username) != nullptr || store_.findCourier(username) != nullptr ||
        store_.findAdmin(username) != nullptr) {
        return ProtocolCodec::error("BAD_REQUEST", "用户名已存在");
    }
    if (store_.accountPhoneExists(phone)) {
        return ProtocolCodec::error("BAD_REQUEST", "手机号已被其他账号绑定");
    }
    store_.addCourier(Courier(username, name, phone, password, 0.0));
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存快递员信息失败");
    }
    return ProtocolCodec::ok("快递员添加成功");
}

ProtocolMessage LogisticsService::handleLogin(const ProtocolMessage& request) {
    std::string error;
    if (!verifyRole(request.field("role"), request.field("username"), request.field("password"), error)) {
        return ProtocolCodec::error("AUTH_FAILED", error);
    }
    ProtocolMessage response = ProtocolCodec::ok("登录成功");
    response.setField("role", request.field("role"));
    response.setField("username", request.field("username"));
    response.setField("sessionId", createSessionId(request.field("role"), request.field("username")));
    return response;
}

ProtocolMessage LogisticsService::handleSendParcel(const ProtocolMessage& request) {
    std::string authError;
    std::string sender;
    // 发件必须由普通用户发起，服务端用 authUser 作为真正发件人，不能信任客户端另传 sender。
    if (!verifySession("USER", request, sender, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::string receiver = request.field("receiver");
    std::string description = request.field("description");
    std::string type = request.field("type");
    double quantity = 0.0;
    if (!TextCodec::parseDouble(request.field("quantity"), quantity) || !TextCodec::isValidAmount(quantity)) {
        return ProtocolCodec::error("BAD_REQUEST", "重量或本数必须大于 0 且不超过 1000000");
    }
    // 图书按本数计费，所以必须是正整数。
    if (request.field("type") == "BOOK" && std::floor(quantity) != quantity) {
        return ProtocolCodec::error("BAD_REQUEST", "图书数量必须为正整数");
    }
    User* senderUser = store_.findUser(sender);
    if (senderUser == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "发件人不存在");
    }
    if (store_.findUser(receiver) == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "收件人不存在");
    }
    if (!TextCodec::isValidText(description, 120)) {
        return ProtocolCodec::error("BAD_REQUEST", "物品描述不能为空，且不能超过 120 个字符");
    }
    // 多态计费：具体类型由协议字段 type 决定，业务层统一通过 Item::getPrice() 计算。
    std::unique_ptr<Item> item = ItemFactory::create(type, description, quantity);
    if (!item) {
        return ProtocolCodec::error("BAD_REQUEST", "快递类型无效");
    }
    double fee = item->getPrice();
    if (!senderUser->withdraw(fee)) {
        return ProtocolCodec::error("INSUFFICIENT_BALANCE", "余额不足，本次需要 " + TextCodec::formatMoney(fee) + " 元");
    }
    Admin* admin = defaultAdmin();
    if (admin != nullptr) {
        admin->deposit(fee);
    }
    // 新快递从 PENDING_PICKUP 开始，由管理员分配快递员后再揽收。
    std::string parcelId = Clock::parcelId(store_.nextParcelSequence());
    store_.addParcel(Parcel(parcelId, Clock::now(), "", "", sender, receiver,
                            ParcelStatus::PendingPickup, item->description(), item->typeText(),
                            item->quantity(), fee, ""));
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存快递信息失败");
    }
    ProtocolMessage response = ProtocolCodec::ok("快递发送成功");
    response.setField("parcelId", parcelId);
    response.setField("fee", TextCodec::formatMoney(fee));
    return response;
}

ProtocolMessage LogisticsService::handleRechargeUser(const ProtocolMessage& request) {
    std::string authError;
    std::string username;
    if (!verifySession("USER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    double amount = 0.0;
    if (!TextCodec::parseDouble(request.field("amount"), amount) || !TextCodec::isValidAmount(amount)) {
        return ProtocolCodec::error("BAD_REQUEST", "充值金额必须大于 0，且不能超过 1000000.00 元");
    }
    User* user = store_.findUser(username);
    if (user == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "用户不存在");
    }
    // 网络版提供充值接口，保证新注册用户也能先充值再完成寄件流程。
    user->deposit(amount);
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存充值结果失败");
    }
    ProtocolMessage response = ProtocolCodec::ok("充值成功");
    response.setField("balance", TextCodec::formatMoney(user->balance()));
    return response;
}

ProtocolMessage LogisticsService::handleChangePassword(const ProtocolMessage& request) {
    std::string authError;
    std::string username;
    if (!verifySession("USER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::string oldPassword = request.field("oldPassword");
    std::string newPassword = request.field("newPassword");
    User* user = store_.findUser(username);
    if (user == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "用户不存在");
    }
    if (!user->checkPassword(oldPassword)) {
        return ProtocolCodec::error("AUTH_FAILED", "原密码错误");
    }
    if (!TextCodec::isValidPassword(newPassword)) {
        return ProtocolCodec::error("BAD_REQUEST", "新密码长度应为 4-32 位");
    }
    user->changePassword(newPassword);
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存密码失败");
    }
    return ProtocolCodec::ok("密码修改成功");
}

ProtocolMessage LogisticsService::handleQueryBalance(const ProtocolMessage& request) const {
    std::string role = request.field("role");
    std::string authError;
    std::string username;
    if (role == "USER") {
        if (!verifySession("USER", request, username, authError)) {
            return ProtocolCodec::error("PERMISSION_DENIED", authError);
        }
        const User* user = store_.findUser(username);
        if (user == nullptr) {
            return ProtocolCodec::error("NOT_FOUND", "用户不存在");
        }
        ProtocolMessage response = ProtocolCodec::ok("余额查询成功");
        response.setField("balance", TextCodec::formatMoney(user->balance()));
        return response;
    }
    if (role == "COURIER") {
        if (!verifySession("COURIER", request, username, authError)) {
            return ProtocolCodec::error("PERMISSION_DENIED", authError);
        }
        const Courier* courier = store_.findCourier(username);
        if (courier == nullptr) {
            return ProtocolCodec::error("NOT_FOUND", "快递员不存在");
        }
        ProtocolMessage response = ProtocolCodec::ok("余额查询成功");
        response.setField("balance", TextCodec::formatMoney(courier->balance()));
        return response;
    }
    if (role == "ADMIN") {
        if (!verifySession("ADMIN", request, username, authError)) {
            return ProtocolCodec::error("PERMISSION_DENIED", authError);
        }
        const Admin* admin = store_.findAdmin(username);
        if (admin == nullptr) {
            return ProtocolCodec::error("NOT_FOUND", "管理员不存在");
        }
        ProtocolMessage response = ProtocolCodec::ok("公司账户余额查询成功");
        response.setField("balance", TextCodec::formatMoney(admin->balance()));
        return response;
    }
    return ProtocolCodec::error("BAD_REQUEST", "身份必须为 USER、COURIER 或 ADMIN");
}

ProtocolMessage LogisticsService::handleDeleteCourier(const ProtocolMessage& request) {
    std::string authError;
    std::string adminUsername;
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::string username = request.field("username");
    if (store_.findCourier(username) == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递员不存在");
    }
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == username && parcel.status() != ParcelStatus::Signed) {
            return ProtocolCodec::error("INVALID_STATE", "该快递员存在未完成快递，不能删除");
        }
    }
    if (!store_.removeCourier(username)) {
        return ProtocolCodec::error("SERVER_ERROR", "删除快递员失败");
    }
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存删除结果失败");
    }
    return ProtocolCodec::ok("快递员删除成功");
}

ProtocolMessage LogisticsService::handleListUserParcels(const ProtocolMessage& request) const {
    std::string authError;
    std::string username;
    if (!verifySession("USER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::string direction = request.field("direction");
    std::ostringstream data;
    int count = 0;
    for (const Parcel& parcel : store_.parcels()) {
        bool owned = direction == "SENT" ? parcel.sender() == username
            : parcel.receiver() == username;
        if (owned && parcel.matches(request.field("sender"), request.field("receiver"),
                                   request.field("time"), request.field("parcelId"),
                                   request.field("status"))) {
            if (count > 0) {
                data << "\n";
            }
            data << parcel.summary();
            ++count;
        }
    }
    ProtocolMessage response = ProtocolCodec::ok("用户快递记录查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleListCourierTasks(const ProtocolMessage& request) const {
    std::string authError;
    std::string username;
    if (!verifySession("COURIER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == username &&
            parcel.matches(request.field("sender"), request.field("receiver"),
                           request.field("time"), request.field("parcelId"),
                           request.field("status"))) {
            if (count > 0) {
                data << "\n";
            }
            data << parcel.summary();
            ++count;
        }
    }
    ProtocolMessage response = ProtocolCodec::ok("快递员任务查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleAdminListUsers(const ProtocolMessage& request) const {
    std::string authError;
    std::string adminUsername;
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const User& user : store_.users()) {
        if (count > 0) {
            data << "\n";
        }
        data << user.username() << "," << user.name() << "," << user.phone()
             << ",balance=" << TextCodec::formatMoney(user.balance())
             << ",address=" << user.address();
        ++count;
    }
    ProtocolMessage response = ProtocolCodec::ok("用户列表查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleAdminListCouriers(const ProtocolMessage& request) const {
    std::string authError;
    std::string adminUsername;
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const Courier& courier : store_.couriers()) {
        if (count > 0) {
            data << "\n";
        }
        data << courier.username() << "," << courier.name() << "," << courier.phone()
             << ",balance=" << TextCodec::formatMoney(courier.balance());
        ++count;
    }
    ProtocolMessage response = ProtocolCodec::ok("快递员列表查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleAdminListParcels(const ProtocolMessage& request) const {
    std::string authError;
    std::string adminUsername;
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.matches(request.field("sender"), request.field("receiver"),
                           request.field("time"), request.field("parcelId"),
                           request.field("status"))) {
            if (count > 0) {
                data << "\n";
            }
            data << parcel.summary();
            ++count;
        }
    }
    ProtocolMessage response = ProtocolCodec::ok("快递历史查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleListPendingPickup(const ProtocolMessage& request) const {
    std::string authError;
    std::string username;
    if (!verifySession("COURIER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == username && parcel.isPendingPickup()) {
            if (count > 0) {
                data << "\n";
            }
            data << parcel.summary();
            ++count;
        }
    }
    ProtocolMessage response = ProtocolCodec::ok("待揽收任务查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleAssignCourier(const ProtocolMessage& request) {
    std::string authError;
    std::string adminUsername;
    // 分配快递员是管理员操作；服务端检查快递、快递员和状态，防止非法分配。
    if (!verifySession("ADMIN", request, adminUsername, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    Parcel* parcel = store_.findParcel(request.field("parcelId"));
    if (parcel == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递不存在");
    }
    if (store_.findCourier(request.field("courier")) == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递员不存在");
    }
    if (!parcel->isPendingPickup()) {
        return ProtocolCodec::error("INVALID_STATE", "该快递不是待揽收状态");
    }
    if (!parcel->assignCourier(request.field("courier"))) {
        return ProtocolCodec::error("INVALID_STATE", "无法分配快递员");
    }
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存分配结果失败");
    }
    return ProtocolCodec::ok("快递员分配成功");
}

ProtocolMessage LogisticsService::handleCourierPickup(const ProtocolMessage& request) {
    std::string authError;
    std::string username;
    // 快递员揽收必须是“当前登录快递员”揽收“分配给自己”的待揽收快递。
    if (!verifySession("COURIER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    Courier* courier = store_.findCourier(username);
    Parcel* parcel = store_.findParcel(request.field("parcelId"));
    Admin* admin = defaultAdmin();
    if (courier == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递员不存在");
    }
    if (parcel == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递不存在");
    }
    if (parcel->courier() != courier->username() || !parcel->isPendingPickup()) {
        return ProtocolCodec::error("INVALID_STATE", "该快递未分配给当前快递员或不是待揽收状态");
    }
    // 题目要求快递员获得快递费 50% 分成，由管理员账户支付。
    double share = parcel->fee() * 0.5;
    if (admin == nullptr || !admin->withdraw(share)) {
        return ProtocolCodec::error("SERVER_ERROR", "管理员账户余额不足，无法支付分成");
    }
    if (!parcel->pickupBy(courier->username(), Clock::now())) {
        admin->deposit(share);
        return ProtocolCodec::error("INVALID_STATE", "揽收失败");
    }
    courier->deposit(share);
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存揽收结果失败");
    }
    ProtocolMessage response = ProtocolCodec::ok("快递揽收成功");
    response.setField("commission", TextCodec::formatMoney(share));
    return response;
}

ProtocolMessage LogisticsService::handleListUnsigned(const ProtocolMessage& request) const {
    std::string authError;
    std::string username;
    // 用户只能查看自己作为收件人的待签收快递。
    if (!verifySession("USER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    std::ostringstream data;
    int count = 0;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.receiver() == username && parcel.isPendingSign()) {
            if (count > 0) {
                data << "\n";
            }
            data << parcel.summary();
            ++count;
        }
    }
    ProtocolMessage response = ProtocolCodec::ok("未签收快递查询成功");
    response.setField("count", std::to_string(count));
    response.setField("data", data.str());
    return response;
}

ProtocolMessage LogisticsService::handleSignParcel(const ProtocolMessage& request) {
    std::string authError;
    std::string username;
    // 签收同样在服务端校验：必须属于当前用户，且状态必须是 PENDING_SIGN。
    if (!verifySession("USER", request, username, authError)) {
        return ProtocolCodec::error("PERMISSION_DENIED", authError);
    }
    Parcel* parcel = store_.findParcel(request.field("parcelId"));
    if (parcel == nullptr) {
        return ProtocolCodec::error("NOT_FOUND", "快递不存在");
    }
    if (parcel->receiver() != username || !parcel->isPendingSign()) {
        return ProtocolCodec::error("INVALID_STATE", "该快递不属于当前用户或不是待签收状态");
    }
    if (!parcel->sign(Clock::now())) {
        return ProtocolCodec::error("INVALID_STATE", "签收失败");
    }
    if (!store_.saveAll()) {
        return ProtocolCodec::error("SERVER_ERROR", "保存签收结果失败");
    }
    return ProtocolCodec::ok("快递签收成功");
}

ProtocolMessage LogisticsService::handleLogout(const ProtocolMessage& request) {
    std::map<std::string, SessionRecord>::iterator it = sessions_.find(request.field("sessionId"));
    if (it == sessions_.end()) {
        return ProtocolCodec::error("AUTH_FAILED", "会话不存在或已退出");
    }
    sessions_.erase(it);
    return ProtocolCodec::ok("退出登录成功");
}

ProtocolMessage LogisticsService::handle(const ProtocolMessage& request) {
    std::lock_guard<std::mutex> guard(mutex_);
    // 请求分发中心：根据 ACTION 调用对应处理函数。
    // 每个处理函数返回统一的 ProtocolMessage，最终由 ServerApplication 编码发送给客户端。
    if (request.action() == "REGISTER_USER") {
        return handleRegisterUser(request);
    }
    if (request.action() == "ADD_COURIER") {
        return handleAddCourier(request);
    }
    if (request.action() == "LOGIN") {
        return handleLogin(request);
    }
    if (request.action() == "SEND_PARCEL") {
        return handleSendParcel(request);
    }
    if (request.action() == "RECHARGE_USER") {
        return handleRechargeUser(request);
    }
    if (request.action() == "CHANGE_PASSWORD") {
        return handleChangePassword(request);
    }
    if (request.action() == "QUERY_BALANCE") {
        return handleQueryBalance(request);
    }
    if (request.action() == "DELETE_COURIER") {
        return handleDeleteCourier(request);
    }
    if (request.action() == "LIST_USER_PARCELS") {
        return handleListUserParcels(request);
    }
    if (request.action() == "LIST_COURIER_TASKS") {
        return handleListCourierTasks(request);
    }
    if (request.action() == "ADMIN_LIST_USERS") {
        return handleAdminListUsers(request);
    }
    if (request.action() == "ADMIN_LIST_COURIERS") {
        return handleAdminListCouriers(request);
    }
    if (request.action() == "ADMIN_LIST_PARCELS") {
        return handleAdminListParcels(request);
    }
    if (request.action() == "LIST_PENDING_PICKUP") {
        return handleListPendingPickup(request);
    }
    if (request.action() == "ASSIGN_COURIER") {
        return handleAssignCourier(request);
    }
    if (request.action() == "COURIER_PICKUP") {
        return handleCourierPickup(request);
    }
    if (request.action() == "LIST_UNSIGNED") {
        return handleListUnsigned(request);
    }
    if (request.action() == "SIGN_PARCEL") {
        return handleSignParcel(request);
    }
    if (request.action() == "LOGOUT") {
        return handleLogout(request);
    }
    if (request.action() == "QUIT") {
        return ProtocolCodec::ok("再见");
    }
    return ProtocolCodec::error("BAD_REQUEST", "未知请求类型");
}

ServerApplication::ServerApplication(int port, int maxConnections, const std::string& dataDir)
    : port_(port), maxConnections_(maxConnections), service_(dataDir) {}

void ServerApplication::handleClient(TcpSocket& client) {
    std::string payload;
    // 每个 TCP 连接读取一条带长度前缀的请求；读取失败时返回 NETWORK_ERROR。
    if (!client.receiveMessage(payload)) {
        client.sendMessage(ProtocolCodec::encode(ProtocolCodec::error("NETWORK_ERROR", "failed to read request")));
        return;
    }
    ProtocolMessage request;
    std::string error;
    if (!ProtocolCodec::decode(payload, request, error)) {
        client.sendMessage(ProtocolCodec::encode(ProtocolCodec::error("BAD_REQUEST", error)));
        return;
    }
    // 解码成功后交给业务服务处理。客户端每次菜单操作新建连接，因此这里处理完即可返回。
    ProtocolMessage response = service_.handle(request);
    client.sendMessage(ProtocolCodec::encode(response));
}

int ServerApplication::run() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    SocketRuntime runtime;
    if (!runtime.ok()) {
        std::cout << "socket 初始化失败。\n";
        return 1;
    }
    if (!service_.initialize()) {
        std::cout << "初始化服务端数据失败。\n";
        return 1;
    }
    TcpServer server;
    std::string error;
    if (!server.listenOn(port_, error)) {
        std::cout << "监听失败：" << error << '\n';
        return 1;
    }
    std::cout << "物流管理系统服务端已启动，监听端口：" << port_ << '\n';
    int handled = 0;
    // maxConnections 为 0 表示一直运行；自动测试时传入固定次数，方便服务端自动退出。
    while (maxConnections_ <= 0 || handled < maxConnections_) {
        TcpSocket client = server.acceptClient(error);
        if (!client.valid()) {
            std::cout << "接收客户端连接失败：" << error << '\n';
            continue;
        }
        if (maxConnections_ > 0) {
            handleClient(client);
        } else {
            std::thread worker([this, movedClient = std::move(client)]() mutable {
                handleClient(movedClient);
            });
            worker.detach();
        }
        ++handled;
    }
    server.close();
    return 0;
}

} // 命名空间 experiment3
