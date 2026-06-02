#include "LogisticsSystem.hpp"

#include <chrono>
#include <ctime>
#include <cmath>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace experiment2 {

/*
 * 实验二实现文件说明：
 *
 * 相比实验一，本文件新增两类课程重点：
 * 1. 账户继承体系：AccountBase -> User/Courier，减少用户名、密码、余额等重复代码。
 * 2. 物品多态体系：Item -> FragileItem/BookItem/NormalItem，用虚函数 getPrice() 计算不同费用。
 *
 * 业务层仍然遵循分层设计：
 * - DataStore：加载和保存 users/admins/couriers/parcels 四类文本文件；
 * - LogisticsSystem：处理扣费、入账、分配、揽收、签收等业务规则；
 * - ConsoleApp：负责菜单交互，不直接修改文件。
 */

std::string TextCodec::sanitize(const std::string& value) {
    std::string result = value;
    // 替换分隔符和换行符，保证一个对象仍只占一行。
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
    // 记录采用简单的竖线分隔结构存储。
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
    output << "E2" << std::put_time(&localTime, "%Y%m%d") << std::setw(6)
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

void QueryCondition::setStatusText(const std::string& statusText) {
    statusText_ = statusText;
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

const std::string& QueryCondition::statusText() const {
    return statusText_;
}

const std::string& QueryCondition::keyword() const {
    return keyword_;
}

AccountBase::AccountBase() : balance_(0.0) {}

AccountBase::AccountBase(const std::string& username, const std::string& name,
                         const std::string& phone, const std::string& password,
                         double balance)
    : username_(username), name_(name), phone_(phone), password_(password), balance_(balance) {}

// 虚析构函数的实现可以为空；关键是头文件中声明为 virtual，
// 这样通过 AccountBase 指针销毁派生类对象时析构链是完整的。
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

void AccountBase::changePassword(const std::string& newPassword) {
    password_ = newPassword;
}

void AccountBase::deposit(double amount) {
    // 账户入账操作放在基类中，User 和 Courier 都能复用。
    balance_ += amount;
}

bool AccountBase::withdraw(double amount) {
    // 出账前检查余额，返回 bool 表示是否成功，调用者据此决定业务是否继续。
    if (balance_ < amount) {
        return false;
    }
    balance_ -= amount;
    return true;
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

Courier::Courier(const std::string& username, const std::string& name, const std::string& phone,
                 const std::string& password, double balance)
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

// Item 是抽象基类，析构函数声明为 virtual，便于通过 Item* 正确销毁派生类。
Item::~Item() = default;

const std::string& Item::description() const {
    return description_;
}

double Item::quantity() const {
    return quantity_;
}

FragileItem::FragileItem(const std::string& description, double kilograms)
    : Item(description, kilograms) {}

// 易碎品按重量计费：8 元/kg。
double FragileItem::getPrice() const {
    return quantity_ * 8.0;
}

std::string FragileItem::typeText() const {
    return "FRAGILE";
}

std::string FragileItem::unitText() const {
    return "kg";
}

BookItem::BookItem(const std::string& description, double count)
    : Item(description, count) {}

// 图书按本数计费：2 元/本。业务层会额外要求本数为正整数。
double BookItem::getPrice() const {
    return quantity_ * 2.0;
}

std::string BookItem::typeText() const {
    return "BOOK";
}

std::string BookItem::unitText() const {
    return "book";
}

NormalItem::NormalItem(const std::string& description, double kilograms)
    : Item(description, kilograms) {}

// 普通快递按重量计费：5 元/kg。
double NormalItem::getPrice() const {
    return quantity_ * 5.0;
}

std::string NormalItem::typeText() const {
    return "NORMAL";
}

std::string NormalItem::unitText() const {
    return "kg";
}

std::unique_ptr<Item> ItemFactory::create(const std::string& typeText,
                                          const std::string& description,
                                          double quantity) {
    /*
     * 工厂方法把“根据类型创建哪个派生类”的判断集中在这里。
     * 返回类型是 unique_ptr<Item>，业务层只依赖抽象基类 Item，
     * 调用 getPrice() 时自动根据实际派生类执行对应公式。
     */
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

std::string ItemFactory::typeFromChoice(int choice) {
    if (choice == 1) {
        return "FRAGILE";
    }
    if (choice == 2) {
        return "BOOK";
    }
    if (choice == 3) {
        return "NORMAL";
    }
    return "";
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

const std::string& Parcel::sendTime() const {
    return sendTime_;
}

const std::string& Parcel::pickupTime() const {
    return pickupTime_;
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

const std::string& Parcel::itemType() const {
    return itemType_;
}

double Parcel::quantity() const {
    return quantity_;
}

double Parcel::fee() const {
    return fee_;
}

const std::string& Parcel::courier() const {
    return courier_;
}

bool Parcel::isPendingPickup() const {
    return status_ == ParcelStatus::PendingPickup;
}

bool Parcel::isPendingSign() const {
    return status_ == ParcelStatus::PendingSign;
}

bool Parcel::assignCourier(const std::string& courier) {
    if (status_ != ParcelStatus::PendingPickup || courier.empty()) {
        return false;
    }
    // 分配快递员只记录 courier，不改变状态；真正揽收由快递员操作完成。
    courier_ = courier;
    return true;
}

bool Parcel::pickupBy(const std::string& courier, const std::string& pickupTime) {
    if (status_ != ParcelStatus::PendingPickup || courier_ != courier) {
        return false;
    }
    // 揽收成功后，快递从“待揽收”进入“待签收”，并记录揽收时间。
    status_ = ParcelStatus::PendingSign;
    pickupTime_ = pickupTime;
    return true;
}

bool Parcel::sign(const std::string& receiveTime) {
    if (status_ != ParcelStatus::PendingSign) {
        return false;
    }
    // 签收是最后一个状态变化，完成后不能再次揽收或重复签收。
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
    if (!TextCodec::containsIgnoreCase(statusToText(status_), condition.statusText())) {
        return false;
    }
    if (!condition.timeText().empty()) {
        bool inSend = TextCodec::containsIgnoreCase(sendTime_, condition.timeText());
        bool inPickup = TextCodec::containsIgnoreCase(pickupTime_, condition.timeText());
        bool inReceive = TextCodec::containsIgnoreCase(receiveTime_, condition.timeText());
        if (!inSend && !inPickup && !inReceive) {
            return false;
        }
    }
    if (!condition.keyword().empty()) {
        bool matched = TextCodec::containsIgnoreCase(id_, condition.keyword())
            || TextCodec::containsIgnoreCase(sender_, condition.keyword())
            || TextCodec::containsIgnoreCase(receiver_, condition.keyword())
            || TextCodec::containsIgnoreCase(courier_, condition.keyword())
            || TextCodec::containsIgnoreCase(sendTime_, condition.keyword())
            || TextCodec::containsIgnoreCase(pickupTime_, condition.keyword())
            || TextCodec::containsIgnoreCase(receiveTime_, condition.keyword())
            || TextCodec::containsIgnoreCase(statusToText(status_), condition.keyword())
            || TextCodec::containsIgnoreCase(description_, condition.keyword())
            || TextCodec::containsIgnoreCase(itemType_, condition.keyword());
        if (!matched) {
            return false;
        }
    }
    return true;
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
    // 每次加载前先清空内存集合，保证内存状态与文件状态一致。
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
    // 默认管理员用于收取快递费和支付快递员分成，缺失时自动创建。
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
        // 使用 const 引用遍历，避免复制对象，也承诺保存过程不修改用户。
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

const std::vector<User>& DataStore::users() const {
    return users_;
}

const std::vector<Admin>& DataStore::admins() const {
    return admins_;
}

const std::vector<Courier>& DataStore::couriers() const {
    return couriers_;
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

int DataStore::nextParcelSequence() const {
    return static_cast<int>(parcels_.size()) + 1;
}

LogisticsSystem::LogisticsSystem(const std::string& dataDir) : store_(dataDir) {}

Admin* LogisticsSystem::defaultAdmin() {
    return store_.findAdmin("admin");
}

const Admin* LogisticsSystem::defaultAdmin() const {
    return store_.findAdmin("admin");
}

bool LogisticsSystem::initialize() {
    return store_.load();
}

bool LogisticsSystem::registerUser(const std::string& username, const std::string& name,
                                   const std::string& phone, const std::string& password,
                                   const std::string& address, std::string& message) {
    if (username.empty() || name.empty() || phone.empty() || password.empty() || address.empty()) {
        message = "用户信息不能为空。";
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
    if (store_.findUser(username) != nullptr || store_.findCourier(username) != nullptr ||
        store_.findAdmin(username) != nullptr) {
        message = "用户名已存在。";
        return false;
    }
    if (store_.accountPhoneExists(phone)) {
        message = "手机号已被其他账号绑定。";
        return false;
    }
    store_.addUser(User(username, name, phone, password, 0.0, address));
    if (!store_.saveAll()) {
        message = "保存用户信息失败。";
        return false;
    }
    message = "用户注册成功。";
    return true;
}

bool LogisticsSystem::loginUser(const std::string& username, const std::string& password,
                                std::string& message) const {
    const User* user = store_.findUser(username);
    if (user == nullptr || !user->checkPassword(password)) {
        message = "用户账号或密码错误。";
        return false;
    }
    message = "用户登录成功。";
    return true;
}

bool LogisticsSystem::loginCourier(const std::string& username, const std::string& password,
                                   std::string& message) const {
    const Courier* courier = store_.findCourier(username);
    if (courier == nullptr || !courier->checkPassword(password)) {
        message = "快递员账号或密码错误。";
        return false;
    }
    message = "快递员登录成功。";
    return true;
}

bool LogisticsSystem::loginAdmin(const std::string& username, const std::string& password,
                                 std::string& message) const {
    const Admin* admin = store_.findAdmin(username);
    if (admin == nullptr || !admin->checkPassword(password)) {
        message = "管理员账号或密码错误。";
        return false;
    }
    message = "管理员登录成功。";
    return true;
}

bool LogisticsSystem::changeUserPassword(const std::string& username, const std::string& oldPassword,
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
    user->changePassword(newPassword);
    if (!store_.saveAll()) {
        message = "保存密码失败。";
        return false;
    }
    message = "密码修改成功。";
    return true;
}

bool LogisticsSystem::rechargeUser(const std::string& username, double amount, std::string& message) {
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

bool LogisticsSystem::addCourier(const std::string& username, const std::string& name,
                                 const std::string& phone, const std::string& password,
                                 std::string& message) {
    if (username.empty() || name.empty() || phone.empty() || password.empty()) {
        message = "快递员信息不能为空。";
        return false;
    }
    if (!TextCodec::isValidText(username, 32) || !TextCodec::isValidText(name, 32)) {
        message = "快递员用户名或姓名长度不合法。";
        return false;
    }
    if (!TextCodec::isValidPhone(phone)) {
        message = "快递员电话格式不合法。";
        return false;
    }
    if (!TextCodec::isValidPassword(password)) {
        message = "快递员密码长度应为 4-32 位。";
        return false;
    }
    // 三种身份共用用户名命名空间，避免同一用户名既是用户又是快递员造成权限混乱。
    if (store_.findUser(username) != nullptr || store_.findCourier(username) != nullptr ||
        store_.findAdmin(username) != nullptr) {
        message = "用户名已存在。";
        return false;
    }
    if (store_.accountPhoneExists(phone)) {
        message = "手机号已被其他账号绑定。";
        return false;
    }
    store_.addCourier(Courier(username, name, phone, password, 0.0));
    if (!store_.saveAll()) {
        message = "保存快递员信息失败。";
        return false;
    }
    message = "快递员添加成功。";
    return true;
}

bool LogisticsSystem::deleteCourier(const std::string& username, std::string& message) {
    if (store_.findCourier(username) == nullptr) {
        message = "快递员不存在。";
        return false;
    }
    // 如果快递员还有未完成快递，删除会导致任务无人负责，所以拒绝删除。
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == username && parcel.status() != ParcelStatus::Signed) {
            message = "该快递员存在未完成快递，不能删除。";
            return false;
        }
    }
    if (!store_.removeCourier(username)) {
        message = "删除快递员失败。";
        return false;
    }
    if (!store_.saveAll()) {
        message = "保存删除结果失败。";
        return false;
    }
    message = "快递员删除成功。";
    return true;
}

bool LogisticsSystem::sendParcel(const std::string& sender, const std::string& receiver,
                                 const std::string& description, const std::string& itemType,
                                 double quantity, std::string& parcelId, std::string& message) {
    /*
     * 实验二发送快递的关键变化：
     * - 费用不再固定，而是通过 Item 多态计算；
     * - 新快递状态不是待签收，而是待揽收；
     * - 需要管理员后续分配快递员，快递员揽收后才进入待签收。
     */
    User* senderUser = store_.findUser(sender);
    const User* receiverUser = store_.findUser(receiver);
    Admin* admin = defaultAdmin();
    if (senderUser == nullptr) {
        message = "发件人不存在。";
        return false;
    }
    if (receiverUser == nullptr) {
        message = "收件人不存在。";
        return false;
    }
    if (!TextCodec::isValidText(description, 120) || !TextCodec::isValidAmount(quantity)) {
        message = "物品描述不能为空且不超过 120 个字符，重量/本数必须大于 0 且不超过 1000000。";
        return false;
    }
    // 图书按“本”计费，不能出现 1.5 本，所以这里要求整数。
    if (itemType == "BOOK" && std::floor(quantity) != quantity) {
        message = "图书数量必须为正整数。";
        return false;
    }
    // item 的静态类型是 unique_ptr<Item>，实际对象可能是 FragileItem、BookItem 或 NormalItem。
    std::unique_ptr<Item> item = ItemFactory::create(itemType, description, quantity);
    if (!item) {
        message = "快递类型无效。";
        return false;
    }
    // 多态调用：此处不关心具体类型，运行时调用对应派生类的 getPrice()。
    double fee = item->getPrice();
    if (!senderUser->withdraw(fee)) {
        message = "余额不足，本次需要 " + TextCodec::formatMoney(fee) + " 元。";
        return false;
    }
    if (admin != nullptr) {
        admin->deposit(fee);
    }
    // 实验二新增揽收环节，所以新快递从待揽收状态开始。
    parcelId = Clock::parcelId(store_.nextParcelSequence());
    store_.addParcel(Parcel(parcelId, Clock::now(), "", "", sender, receiver,
                            ParcelStatus::PendingPickup, item->description(), item->typeText(),
                            item->quantity(), fee, ""));
    if (!store_.saveAll()) {
        message = "保存快递信息失败。";
        return false;
    }
    message = "快递发送成功，费用 " + TextCodec::formatMoney(fee) + " 元。";
    return true;
}

bool LogisticsSystem::assignCourier(const std::string& parcelId, const std::string& courierUsername,
                                    std::string& message) {
    // 管理员分配环节必须确认快递存在、快递员存在、快递仍处于待揽收状态。
    Parcel* parcel = store_.findParcel(parcelId);
    if (parcel == nullptr) {
        message = "快递不存在。";
        return false;
    }
    if (store_.findCourier(courierUsername) == nullptr) {
        message = "快递员不存在。";
        return false;
    }
    if (!parcel->isPendingPickup()) {
        message = "该快递不是待揽收状态。";
        return false;
    }
    if (!parcel->assignCourier(courierUsername)) {
        message = "分配快递员失败。";
        return false;
    }
    if (!store_.saveAll()) {
        message = "保存分配结果失败。";
        return false;
    }
    message = "快递员分配成功。";
    return true;
}

bool LogisticsSystem::pickupParcels(const std::string& courierUsername,
                                    const std::vector<std::string>& parcelIds,
                                    std::string& message) {
    /*
     * 快递员揽收的重点：
     * - 只能揽收分配给自己的待揽收快递；
     * - 状态改为 PENDING_SIGN；
     * - 管理员账户支付快递费 50% 给快递员账户。
     */
    Courier* courier = store_.findCourier(courierUsername);
    Admin* admin = defaultAdmin();
    if (courier == nullptr) {
        message = "快递员不存在。";
        return false;
    }
    if (parcelIds.empty()) {
        message = "未选择快递单号。";
        return false;
    }
    int count = 0;
    double commission = 0.0;
    for (const std::string& id : parcelIds) {
        Parcel* parcel = store_.findParcel(id);
        if (parcel != nullptr && parcel->courier() == courierUsername && parcel->isPendingPickup()) {
            // 分成比例按题目要求固定为快递费的 50%。
            double share = parcel->fee() * 0.5;
            if (admin != nullptr && admin->withdraw(share)) {
                // 只有状态流转成功后才向快递员支付分成。
                if (parcel->pickupBy(courierUsername, Clock::now())) {
                    courier->deposit(share);
                    commission += share;
                    ++count;
                } else {
                    admin->deposit(share);
                }
            }
        }
    }
    if (count == 0) {
        message = "没有可揽收的所选快递。";
        return false;
    }
    if (!store_.saveAll()) {
        message = "保存揽收结果失败。";
        return false;
    }
    message = "成功揽收 " + std::to_string(count) + " 件快递，获得分成 "
        + TextCodec::formatMoney(commission) + " 元。";
    return true;
}

bool LogisticsSystem::signParcels(const std::string& receiver, const std::vector<std::string>& parcelIds,
                                  std::string& message) {
    // 签收仍然只能由收件人本人完成，并且只允许待签收状态的快递签收。
    if (store_.findUser(receiver) == nullptr) {
        message = "收件用户不存在。";
        return false;
    }
    if (parcelIds.empty()) {
        message = "未选择快递单号。";
        return false;
    }
    int count = 0;
    for (const std::string& id : parcelIds) {
        Parcel* parcel = store_.findParcel(id);
        if (parcel != nullptr && parcel->receiver() == receiver && parcel->isPendingSign()) {
            if (parcel->sign(Clock::now())) {
                ++count;
            }
        }
    }
    if (count == 0) {
        message = "没有可签收的所选快递。";
        return false;
    }
    if (!store_.saveAll()) {
        message = "保存签收结果失败。";
        return false;
    }
    message = "成功签收 " + std::to_string(count) + " 件快递。";
    return true;
}

std::vector<Parcel> LogisticsSystem::pendingSignParcelsFor(const std::string& username) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.receiver() == username && parcel.isPendingSign()) {
            result.push_back(parcel);
        }
    }
    return result;
}

std::vector<Parcel> LogisticsSystem::pendingPickupParcelsForCourier(const std::string& courierUsername) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == courierUsername && parcel.isPendingPickup()) {
            result.push_back(parcel);
        }
    }
    return result;
}

std::vector<Parcel> LogisticsSystem::searchUserParcels(const std::string& username, bool sent,
                                                       const QueryCondition& condition) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        bool owned = sent ? parcel.sender() == username : parcel.receiver() == username;
        if (owned && parcel.matches(condition)) {
            result.push_back(parcel);
        }
    }
    return result;
}

std::vector<Parcel> LogisticsSystem::searchCourierParcels(const std::string& courierUsername,
                                                          const QueryCondition& condition) const {
    std::vector<Parcel> result;
    for (const Parcel& parcel : store_.parcels()) {
        if (parcel.courier() == courierUsername && parcel.matches(condition)) {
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

const std::vector<User>& LogisticsSystem::users() const {
    return store_.users();
}

const std::vector<Courier>& LogisticsSystem::couriers() const {
    return store_.couriers();
}

const std::vector<Admin>& LogisticsSystem::admins() const {
    return store_.admins();
}

double LogisticsSystem::userBalanceOf(const std::string& username) const {
    const User* user = store_.findUser(username);
    return user == nullptr ? -1.0 : user->balance();
}

double LogisticsSystem::courierBalanceOf(const std::string& username) const {
    const Courier* courier = store_.findCourier(username);
    return courier == nullptr ? -1.0 : courier->balance();
}

bool LogisticsSystem::save() const {
    return store_.saveAll();
}

ConsoleApp::ConsoleApp(const std::string& dataDir) : system_(dataDir) {}

void ConsoleApp::configureConsoleEncoding() const {
#ifdef _WIN32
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

double ConsoleApp::readNumber(const std::string& prompt) const {
    double value = 0.0;
    std::string text = readLine(prompt);
    if (!TextCodec::parseDouble(text, value)) {
        return -1.0;
    }
    return value;
}

int ConsoleApp::readChoice(const std::string& prompt) const {
    std::string text = readLine(prompt);
    std::istringstream input(text);
    int choice = -1;
    input >> choice;
    return choice;
}

std::vector<std::string> ConsoleApp::readIds(const std::string& prompt) const {
    std::istringstream input(readLine(prompt));
    std::vector<std::string> ids;
    std::string id;
    while (input >> id) {
        ids.push_back(id);
    }
    return ids;
}

QueryCondition ConsoleApp::readQueryCondition(bool includeStatus) const {
    QueryCondition condition;
    std::cout << "提示：所有筛选都支持模糊匹配；不确定填哪个时，可只填写综合关键词。\n";
    condition.setKeyword(readLine("综合关键词（可匹配单号/用户/快递员/时间/状态/描述，留空表示不限）："));
    condition.setSender(readLine("发件人筛选（可输入部分用户名，留空表示不限）："));
    condition.setReceiver(readLine("收件人筛选（可输入部分用户名，留空表示不限）："));
    condition.setTimeText(readLine("时间关键词筛选（如 2026-05，留空表示不限）："));
    condition.setParcelId(readLine("快递单号筛选（可输入部分单号，留空表示不限）："));
    if (includeStatus) {
        std::cout << "状态可填：PENDING_PICKUP(待揽收) / PENDING_SIGN(待签收) / SIGNED(已签收)\n";
        condition.setStatusText(readLine("状态筛选（支持输入部分英文状态，留空表示不限）："));
    }
    return condition;
}

void ConsoleApp::printParcel(const Parcel& parcel) const {
    std::cout << "单号：" << parcel.id()
              << " | 发件人：" << parcel.sender()
              << " | 收件人：" << parcel.receiver()
              << " | 快递员：" << (parcel.courier().empty() ? "未分配" : parcel.courier())
              << " | 状态：" << statusText(parcel.status())
              << " | 类型：" << itemTypeText(parcel.itemType())
              << " | 数量/重量：" << TextCodec::formatMoney(parcel.quantity())
              << " | 费用：" << TextCodec::formatMoney(parcel.fee()) << " 元"
              << " | 发件时间：" << parcel.sendTime()
              << " | 揽收时间：" << (parcel.pickupTime().empty() ? "未揽收" : parcel.pickupTime())
              << " | 签收时间：" << (parcel.receiveTime().empty() ? "未签收" : parcel.receiveTime())
              << " | 描述：" << parcel.description() << '\n';
}

std::string ConsoleApp::statusText(ParcelStatus status) const {
    if (status == ParcelStatus::PendingPickup) {
        return "待揽收";
    }
    if (status == ParcelStatus::PendingSign) {
        return "待签收";
    }
    return "已签收";
}

std::string ConsoleApp::itemTypeText(const std::string& itemType) const {
    if (itemType == "FRAGILE") {
        return "易碎品";
    }
    if (itemType == "BOOK") {
        return "图书";
    }
    if (itemType == "NORMAL") {
        return "普通快递";
    }
    return itemType;
}

void ConsoleApp::printParcels(const std::vector<Parcel>& parcels) const {
    if (parcels.empty()) {
        std::cout << "暂无快递记录。\n";
        return;
    }
    std::cout << "单号 | 发件人 | 收件人 | 快递员 | 状态 | 类型 | 数量/重量 | 费用 | 发件时间 | 揽收时间 | 签收时间 | 描述\n";
    for (const Parcel& parcel : parcels) {
        printParcel(parcel);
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

void ConsoleApp::loginCourier() {
    std::cout << "\n========== 快递员登录 ==========\n";
    std::string username = readLine("请输入快递员用户名：");
    std::string password = readLine("请输入快递员密码：");
    std::string message;
    if (system_.loginCourier(username, password, message)) {
        std::cout << "[成功] " << message << '\n';
        courierMenu(username);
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

void ConsoleApp::userMenu(const std::string& username) {
    // 用户菜单覆盖普通用户能力：改密、余额、充值、发件、签收、查询。
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统 - 用户端（实验二）==========\n"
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
            std::cout << (system_.changeUserPassword(username, oldPassword, newPassword, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 2) {
            std::cout << "当前余额：" << TextCodec::formatMoney(system_.userBalanceOf(username)) << " 元\n";
        } else if (choice == 3) {
            double amount = readNumber("请输入充值金额：");
            std::cout << (system_.rechargeUser(username, amount, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 4) {
            std::string receiver = readLine("请输入收件人用户名：");
            std::string description = readLine("请输入物品描述：");
            std::cout << "快递类型：1.易碎品（8 元/kg） 2.图书（2 元/本） 3.普通快递（5 元/kg）\n";
            std::string itemType = ItemFactory::typeFromChoice(readChoice("请选择快递类型："));
            double quantity = readNumber("请输入重量或本数：");
            std::string parcelId;
            bool ok = system_.sendParcel(username, receiver, description, itemType, quantity, parcelId, message);
            std::cout << (ok ? "[成功] " : "[失败] ") << message;
            if (ok) {
                std::cout << "\n快递单号：" << parcelId;
            }
            std::cout << '\n';
        } else if (choice == 5) {
            printParcels(system_.pendingSignParcelsFor(username));
        } else if (choice == 6) {
            std::vector<std::string> ids = readIds("请输入要签收的快递单号，多个单号用空格分隔：");
            if (!ids.empty()) {
                std::cout << "将签收以下快递：";
                for (const std::string& id : ids) {
                    std::cout << id << ' ';
                }
                if (readLine("\n确认签收？(Y/N)：") != "Y") {
                    std::cout << "已取消签收。\n";
                    continue;
                }
            }
            std::cout << (system_.signParcels(username, ids, message)
                              ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 7) {
            printParcels(system_.searchUserParcels(username, true, readQueryCondition(true)));
        } else if (choice == 8) {
            printParcels(system_.searchUserParcels(username, false, readQueryCondition(true)));
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
}

void ConsoleApp::courierMenu(const std::string& username) {
    // 快递员菜单只暴露与自己任务相关的功能，体现角色权限区分。
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统 - 快递员端 ==========\n"
                  << "当前快递员：" << username << "\n\n"
                  << "1. 查询余额\n"
                  << "2. 查看待揽收任务\n"
                  << "3. 揽收快递\n"
                  << "4. 查询我的快递任务\n"
                  << "0. 退出登录\n";
        int choice = readChoice("请选择：");
        std::string message;
        if (choice == 1) {
            std::cout << "当前余额：" << TextCodec::formatMoney(system_.courierBalanceOf(username)) << " 元\n";
        } else if (choice == 2) {
            printParcels(system_.pendingPickupParcelsForCourier(username));
        } else if (choice == 3) {
            std::vector<std::string> ids = readIds("请输入要揽收的快递单号，多个单号用空格分隔：");
            if (!ids.empty()) {
                std::cout << "将揽收以下快递：";
                for (const std::string& id : ids) {
                    std::cout << id << ' ';
                }
                if (readLine("\n确认揽收？(Y/N)：") != "Y") {
                    std::cout << "已取消揽收。\n";
                    continue;
                }
            }
            std::cout << (system_.pickupParcels(username, ids, message)
                              ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 4) {
            printParcels(system_.searchCourierParcels(username, readQueryCondition(true)));
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
    }
}

void ConsoleApp::adminMenu(const std::string& username) {
    // 管理员菜单负责平台管理能力：快递员管理、分配任务、全局查询。
    bool running = true;
    while (running) {
        std::cout << "\n========== 物流管理系统 - 管理员端（实验二）==========\n"
                  << "当前管理员：" << username << "\n\n"
                  << "1. 添加快递员\n"
                  << "2. 删除快递员\n"
                  << "3. 为快递分配快递员\n"
                  << "4. 查看所有用户\n"
                  << "5. 查看所有快递员及任务\n"
                  << "6. 查询全部历史快递\n"
                  << "7. 查看管理员账户余额\n"
                  << "0. 退出登录\n";
        int choice = readChoice("请选择：");
        std::string message;
        if (choice == 1) {
            std::string courierUsername = readLine("请输入快递员用户名：");
            std::string name = readLine("请输入快递员姓名：");
            std::string phone = readLine("请输入快递员电话：");
            std::string password = readLine("请输入快递员初始密码：");
            std::string confirmPassword = readLine("请再次输入初始密码：");
            if (password != confirmPassword) {
                std::cout << "[失败] 两次输入的密码不一致。\n";
                continue;
            }
            std::cout << (system_.addCourier(courierUsername, name, phone, password, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 2) {
            std::string courierUsername = readLine("请输入要删除的快递员用户名：");
            std::cout << (system_.deleteCourier(courierUsername, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 3) {
            std::string parcelId = readLine("请输入快递单号：");
            std::string courierUsername = readLine("请输入快递员用户名：");
            std::cout << (system_.assignCourier(parcelId, courierUsername, message) ? "[成功] " : "[失败] ")
                      << message << '\n';
        } else if (choice == 4) {
            std::cout << "用户名 | 姓名 | 电话 | 余额 | 地址\n";
            for (const User& user : system_.users()) {
                std::cout << "用户名：" << user.username()
                          << " | 姓名：" << user.name()
                          << " | 电话：" << user.phone()
                          << " | 余额：" << TextCodec::formatMoney(user.balance()) << " 元"
                          << " | 地址：" << user.address() << '\n';
            }
        } else if (choice == 5) {
            for (const Courier& courier : system_.couriers()) {
                std::cout << "快递员：" << courier.username()
                          << " | 姓名：" << courier.name()
                          << " | 电话：" << courier.phone()
                          << " | 余额：" << TextCodec::formatMoney(courier.balance()) << " 元\n";
                printParcels(system_.searchCourierParcels(courier.username(), QueryCondition()));
            }
        } else if (choice == 6) {
            printParcels(system_.searchAllParcels(readQueryCondition(true)));
        } else if (choice == 7) {
            for (const Admin& admin : system_.admins()) {
                std::cout << "管理员：" << admin.username()
                          << " | 姓名：" << admin.name()
                          << " | 余额：" << TextCodec::formatMoney(admin.balance()) << " 元\n";
            }
        } else if (choice == 0) {
            running = false;
        } else {
            std::cout << "无效选项，请重新输入。\n";
        }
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
        std::cout << "\n========== 物流管理系统（实验二）==========\n"
                  << "1. 新用户注册\n"
                  << "2. 用户登录\n"
                  << "3. 快递员登录\n"
                  << "4. 管理员登录\n"
                  << "0. 退出系统\n";
        int choice = readChoice("请选择：");
        if (choice == 1) {
            registerUser();
        } else if (choice == 2) {
            loginUser();
        } else if (choice == 3) {
            loginCourier();
        } else if (choice == 4) {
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

} // 命名空间 experiment2
