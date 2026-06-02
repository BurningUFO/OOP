#include "../common/Protocol.hpp"

#include <iostream>
#include <string>

/*
 * 实验三网络流程测试：
 * 该测试是真 TCP 请求，不直接调用服务端业务函数。
 * 测试前需要先启动：
 * .\server.exe 5051 20 tests\data_basic
 *
 * 覆盖流程：注册用户 -> 添加快递员 -> 充值 -> 发件 -> 分配 -> 揽收 -> 查看未签收 -> 签收。
 */
class SocketFlowTest {
private:
    experiment3::TcpClient client_;

    bool sendExpectOk(const experiment3::ProtocolMessage& request,
                      experiment3::ProtocolMessage& response) const {
        // 把请求编码成一行文本，通过 TcpClient 发给独立服务端进程，再解码响应。
        std::string responseLine;
        std::string error;
        if (!client_.request(experiment3::ProtocolCodec::encode(request), responseLine, error)) {
            std::cout << "request failed: " << error << '\n';
            return false;
        }
        if (!experiment3::ProtocolCodec::decode(responseLine, response, error)) {
            std::cout << "decode failed: " << error << '\n';
            return false;
        }
        if (response.action() != "OK") {
            std::cout << "server returned error: " << response.field("code")
                      << " " << response.field("message") << '\n';
            return false;
        }
        return true;
    }

    bool sendExpectError(const experiment3::ProtocolMessage& request,
                         const std::string& code) const {
        std::string responseLine;
        std::string error;
        if (!client_.request(experiment3::ProtocolCodec::encode(request), responseLine, error)) {
            std::cout << "request failed: " << error << '\n';
            return false;
        }
        experiment3::ProtocolMessage response;
        if (!experiment3::ProtocolCodec::decode(responseLine, response, error)) {
            std::cout << "decode failed: " << error << '\n';
            return false;
        }
        if (response.action() != "ERR" || response.field("code") != code) {
            std::cout << "expected error " << code << ", got "
                      << response.action() << " " << response.field("code")
                      << " " << response.field("message") << '\n';
            return false;
        }
        return true;
    }

public:
    SocketFlowTest(const std::string& host, int port) : client_(host, port) {}

    int run() const {
        experiment3::SocketRuntime runtime;
        if (!runtime.ok()) {
            std::cout << "socket runtime failed\n";
            return 1;
        }
        experiment3::ProtocolMessage response;
        // 以下每个 ProtocolMessage 对应一次独立 TCP 请求。
        experiment3::ProtocolMessage registerAlice("REGISTER_USER");
        registerAlice.setField("username", "alice");
        registerAlice.setField("name", "Alice");
        registerAlice.setField("phone", "10001");
        registerAlice.setField("password", "pass1");
        registerAlice.setField("address", "Address A");
        if (!sendExpectOk(registerAlice, response)) {
            return 1;
        }
        if (!sendExpectError(registerAlice, "BAD_REQUEST")) {
            return 1;
        }
        experiment3::ProtocolMessage duplicatePhone("REGISTER_USER");
        duplicatePhone.setField("username", "samephone");
        duplicatePhone.setField("name", "SamePhone");
        duplicatePhone.setField("phone", "100-01");
        duplicatePhone.setField("password", "pass1");
        duplicatePhone.setField("address", "Address X");
        if (!sendExpectError(duplicatePhone, "BAD_REQUEST")) {
            return 1;
        }
        experiment3::ProtocolMessage registerBob("REGISTER_USER");
        registerBob.setField("username", "bob");
        registerBob.setField("name", "Bob");
        registerBob.setField("phone", "10002");
        registerBob.setField("password", "pass2");
        registerBob.setField("address", "Address B");
        if (!sendExpectOk(registerBob, response)) {
            return 1;
        }
        experiment3::ProtocolMessage addCourier("ADD_COURIER");
        addCourier.setField("authUser", "admin");
        addCourier.setField("authPassword", "admin123");
        addCourier.setField("username", "carl");
        addCourier.setField("name", "Carl");
        addCourier.setField("phone", "10003");
        addCourier.setField("password", "pass3");
        if (!sendExpectOk(addCourier, response)) {
            return 1;
        }
        experiment3::ProtocolMessage courierDuplicatePhone("ADD_COURIER");
        courierDuplicatePhone.setField("authUser", "admin");
        courierDuplicatePhone.setField("authPassword", "admin123");
        courierDuplicatePhone.setField("username", "sharedphone");
        courierDuplicatePhone.setField("name", "SharedPhone");
        courierDuplicatePhone.setField("phone", "100-01");
        courierDuplicatePhone.setField("password", "pass4");
        if (!sendExpectError(courierDuplicatePhone, "BAD_REQUEST")) {
            return 1;
        }
        experiment3::ProtocolMessage loginAlice("LOGIN");
        loginAlice.setField("role", "USER");
        loginAlice.setField("username", "alice");
        loginAlice.setField("password", "pass1");
        if (!sendExpectOk(loginAlice, response) || response.field("sessionId").empty()) {
            std::cout << "login did not return session\n";
            return 1;
        }
        std::string aliceSession = response.field("sessionId");
        experiment3::ProtocolMessage recharge("RECHARGE_USER");
        recharge.setField("sessionId", aliceSession);
        recharge.setField("amount", "100");
        if (!sendExpectOk(recharge, response)) {
            return 1;
        }
        experiment3::ProtocolMessage sendParcel("SEND_PARCEL");
        sendParcel.setField("sessionId", aliceSession);
        sendParcel.setField("receiver", "bob");
        sendParcel.setField("description", "normal parcel");
        sendParcel.setField("type", "NORMAL");
        sendParcel.setField("quantity", "2");
        if (!sendExpectOk(sendParcel, response)) {
            return 1;
        }
        std::string parcelId = response.field("parcelId");
        experiment3::ProtocolMessage loginAdmin("LOGIN");
        loginAdmin.setField("role", "ADMIN");
        loginAdmin.setField("username", "admin");
        loginAdmin.setField("password", "admin123");
        if (!sendExpectOk(loginAdmin, response) || response.field("sessionId").empty()) {
            std::cout << "admin login did not return session\n";
            return 1;
        }
        std::string adminSession = response.field("sessionId");
        experiment3::ProtocolMessage assign("ASSIGN_COURIER");
        assign.setField("sessionId", adminSession);
        assign.setField("parcelId", parcelId);
        assign.setField("courier", "carl");
        if (!sendExpectOk(assign, response)) {
            return 1;
        }
        experiment3::ProtocolMessage loginCourier("LOGIN");
        loginCourier.setField("role", "COURIER");
        loginCourier.setField("username", "carl");
        loginCourier.setField("password", "pass3");
        if (!sendExpectOk(loginCourier, response) || response.field("sessionId").empty()) {
            std::cout << "courier login did not return session\n";
            return 1;
        }
        std::string courierSession = response.field("sessionId");
        experiment3::ProtocolMessage listPickup("LIST_PENDING_PICKUP");
        listPickup.setField("sessionId", courierSession);
        if (!sendExpectOk(listPickup, response) || response.field("count") != "1") {
            std::cout << "pending pickup list mismatch\n";
            return 1;
        }
        experiment3::ProtocolMessage pickup("COURIER_PICKUP");
        pickup.setField("sessionId", courierSession);
        pickup.setField("parcelId", parcelId);
        if (!sendExpectOk(pickup, response)) {
            return 1;
        }
        if (!sendExpectError(pickup, "INVALID_STATE")) {
            return 1;
        }
        experiment3::ProtocolMessage loginBob("LOGIN");
        loginBob.setField("role", "USER");
        loginBob.setField("username", "bob");
        loginBob.setField("password", "pass2");
        if (!sendExpectOk(loginBob, response) || response.field("sessionId").empty()) {
            std::cout << "bob login did not return session\n";
            return 1;
        }
        std::string bobSession = response.field("sessionId");
        experiment3::ProtocolMessage listUnsigned("LIST_UNSIGNED");
        listUnsigned.setField("sessionId", bobSession);
        if (!sendExpectOk(listUnsigned, response) || response.field("count") != "1") {
            std::cout << "unsigned list mismatch\n";
            return 1;
        }
        experiment3::ProtocolMessage sign("SIGN_PARCEL");
        sign.setField("sessionId", bobSession);
        sign.setField("parcelId", parcelId);
        if (!sendExpectOk(sign, response)) {
            return 1;
        }
        if (!sendExpectError(sign, "INVALID_STATE")) {
            return 1;
        }
        std::cout << "experiment3 network flow passed, parcel=" << parcelId << '\n';
        return 0;
    }
};

int main() {
    SocketFlowTest test("127.0.0.1", 5051);
    return test.run();
}
