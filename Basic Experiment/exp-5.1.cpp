#include <clocale>
#include <iomanip>
#include <iostream>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-5.1.cpp" -o "exp-5.1.exe"
 * 运行:
 *   .\exp-5.1.exe
 */

using namespace std;

/*
 * 基础实验 5.1：虚函数与抽象类
 *
 * 课程知识点对应：
 * 1. 静态联编：非虚函数通过基类指针调用时，编译期就绑定到 Vehicle 版本。
 * 2. 动态联编：虚函数通过基类指针/引用调用时，运行期根据实际对象类型调用派生类版本。
 * 3. 抽象类：包含纯虚函数 = 0 的类不能直接实例化，只能作为统一接口。
 * 4. override：显式标记派生类重写虚函数，编译器能检查函数签名是否正确。
 * 5. 虚析构函数：多态基类通常应写 virtual 析构函数，避免通过基类指针删除派生对象时析构不完整。
 *
 * 
 * - 多态成立条件：基类虚函数 + 派生类重写 + 通过基类指针或引用调用。
 * - 纯虚函数把 Vehicle 变成抽象接口，强制具体交通工具提供自己的油耗计算。
 */

namespace {
void pauseAtEnd() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}
}

namespace NonVirtualDemo {
// 第一组：非虚函数。这里故意让 Vehicle::calcFuelConsumption 不是 virtual，
// 用来展示“基类指针调用时不会进入派生类版本”的问题。
class Vehicle {
protected:
    string name;

public:
    explicit Vehicle(const string& vehicle_name) : name(vehicle_name) {}

    double calcFuelConsumption(double distance) const {
        cout << "[非虚函数] 通过 Vehicle 指针调用了基类版本，"
             << name << " 的距离参数为 " << distance << "。" << endl;
        return -1.0;
    }

    string getName() const {
        return name;
    }
};

class Car : public Vehicle {
private:
    double fuelPer100Km;

public:
    Car(const string& car_name, double fuel_consumption)
        : Vehicle(car_name), fuelPer100Km(fuel_consumption) {}

    // 这里的函数只是隐藏了基类同名函数，不构成运行时多态。
    double calcFuelConsumption(double distance_km) const {
        return fuelPer100Km * distance_km / 100.0;
    }
};

class Ship : public Vehicle {
private:
    double fuelPerNauticalMile;

public:
    Ship(const string& ship_name, double fuel_consumption)
        : Vehicle(ship_name), fuelPerNauticalMile(fuel_consumption) {}

    double calcFuelConsumption(double distance_nm) const {
        return fuelPerNauticalMile * distance_nm;
    }
};

class Truck : public Car {
public:
    Truck(const string& truck_name, double fuel_consumption)
        : Car(truck_name, fuel_consumption) {}
};
}

namespace VirtualDemo {
// 第二组：虚函数。Vehicle 提供默认实现，派生类 override 后可以通过基类指针动态绑定。
class Vehicle {
protected:
    string name;

public:
    explicit Vehicle(const string& vehicle_name) : name(vehicle_name) {}
    // 多态基类建议使用 virtual 析构函数，保证将来通过 Vehicle* delete 时析构完整。
    virtual ~Vehicle() {}

    // virtual 是动态多态的关键，告诉编译器这个调用可以运行时决定。
    virtual double calcFuelConsumption(double distance) const {
        cout << "[虚函数] Vehicle 基类默认实现被调用，"
             << name << " 的距离参数为 " << distance << "。" << endl;
        return -1.0;
    }

    string getName() const {
        return name;
    }
};

class Car : public Vehicle {
private:
    double fuelPer100Km;

public:
    Car(const string& car_name, double fuel_consumption)
        : Vehicle(car_name), fuelPer100Km(fuel_consumption) {}

    // override 表示重写基类虚函数；如果参数或 const 写错，编译器会报错。
    double calcFuelConsumption(double distance_km) const override {
        return fuelPer100Km * distance_km / 100.0;
    }
};

class Ship : public Vehicle {
private:
    double fuelPerNauticalMile;

public:
    Ship(const string& ship_name, double fuel_consumption)
        : Vehicle(ship_name), fuelPerNauticalMile(fuel_consumption) {}

    double calcFuelConsumption(double distance_nm) const override {
        return fuelPerNauticalMile * distance_nm;
    }
};

class Truck : public Car {
public:
    Truck(const string& truck_name, double fuel_consumption)
        : Car(truck_name, fuel_consumption) {}

    double calcFuelConsumption(double distance_km) const override {
        return Car::calcFuelConsumption(distance_km);
    }
};
}

namespace AbstractDemo {
// 第三组：抽象类。纯虚函数没有普通基类默认实现，Vehicle 只能作为接口使用。
class Vehicle {
protected:
    string name;

public:
    explicit Vehicle(const string& vehicle_name) : name(vehicle_name) {}
    virtual ~Vehicle() {}

    // = 0 表示纯虚函数；只要类中存在纯虚函数，该类就是抽象类。
    virtual double calcFuelConsumption(double distance) const = 0;

    string getName() const {
        return name;
    }
};

class Car : public Vehicle {
private:
    double fuelPer100Km;

public:
    Car(const string& car_name, double fuel_consumption)
        : Vehicle(car_name), fuelPer100Km(fuel_consumption) {}

    double calcFuelConsumption(double distance_km) const override {
        return fuelPer100Km * distance_km / 100.0;
    }
};

class Ship : public Vehicle {
private:
    double fuelPerNauticalMile;

public:
    Ship(const string& ship_name, double fuel_consumption)
        : Vehicle(ship_name), fuelPerNauticalMile(fuel_consumption) {}

    double calcFuelConsumption(double distance_nm) const override {
        return fuelPerNauticalMile * distance_nm;
    }
};

class Truck : public Car {
public:
    Truck(const string& truck_name, double fuel_consumption)
        : Car(truck_name, fuel_consumption) {}

    double calcFuelConsumption(double distance_km) const override {
        return Car::calcFuelConsumption(distance_km);
    }
};
}

void showNonVirtualComparison() {
    using namespace NonVirtualDemo;

    cout << "\n========== 第一部分：非虚函数 ==========" << endl;
    Car car("家用汽车", 8.2);
    Ship ship("近海轮船", 18.5);
    Truck truck("重型卡车", 26.0);

    // 关键演示：数组类型是 Vehicle*，但里面实际指向 Car/Ship/Truck 对象。
    // 非虚函数情况下，调用由指针的静态类型 Vehicle* 决定。
    Vehicle* vehicles[3] = {&car, &ship, &truck};
    double distances[3] = {120.0, 30.0, 120.0};

    for (int i = 0; i < 3; ++i) {
        double fuel = vehicles[i]->calcFuelConsumption(distances[i]);
        cout << vehicles[i]->getName() << " 通过 Vehicle 指针调用结果: " << fuel << endl;
    }

    cout << "结论：由于 calcFuelConsumption 不是虚函数，"
         << "通过基类指针调用时只会绑定到 Vehicle 的版本。" << endl;
}

void showVirtualComparison() {
    using namespace VirtualDemo;

    cout << "\n========== 第二部分：虚函数 ==========" << endl;
    Car car("家用汽车", 8.2);
    Ship ship("近海轮船", 18.5);
    Truck truck("重型卡车", 26.0);

    // 同样通过 Vehicle* 调用，但 calcFuelConsumption 是 virtual，
    // 所以运行时会根据实际对象类型分派到 Car/Ship/Truck。
    Vehicle* vehicles[3] = {&car, &ship, &truck};
    double distances[3] = {120.0, 30.0, 120.0};

    for (int i = 0; i < 3; ++i) {
        double fuel = vehicles[i]->calcFuelConsumption(distances[i]);
        cout << vehicles[i]->getName() << " 通过 Vehicle 指针调用结果: " << fuel << endl;
    }

    cout << "结论：把 calcFuelConsumption 改为虚函数后，"
         << "通过基类指针会发生动态绑定，调用到实际对象所属类的版本。" << endl;
}

void showAbstractComparison() {
    using namespace AbstractDemo;

    cout << "\n========== 第三部分：纯虚函数 / 抽象类 ==========" << endl;
    cout << "说明：此时 Vehicle 是抽象类，不能直接创建 Vehicle 对象，只能创建派生类对象。" << endl;

    Car car("家用汽车", 8.2);
    Ship ship("近海轮船", 18.5);
    Truck truck("重型卡车", 26.0);

    // 抽象类不能写 Vehicle v; 但可以定义 Vehicle* 或 Vehicle& 指向具体派生类对象。
    Vehicle* vehicles[3] = {&car, &ship, &truck};
    double distances[3] = {120.0, 30.0, 120.0};

    for (int i = 0; i < 3; ++i) {
        double fuel = vehicles[i]->calcFuelConsumption(distances[i]);
        cout << vehicles[i]->getName() << " 通过抽象基类指针调用结果: " << fuel << endl;
    }

    cout << "结论：纯虚函数不仅保留了动态绑定，还强制所有具体派生类必须实现该接口。" << endl;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");
    cout << fixed << setprecision(2);

    cout << "========== 实验 5.1：虚函数与抽象类比较 ==========" << endl;
    cout << "对比目标：同样是 Vehicle 指针，分别观察非虚函数、虚函数、纯虚函数时的调用差异。" << endl;

    showNonVirtualComparison();
    showVirtualComparison();
    showAbstractComparison();

    cout << "\n========== 实验结束 ==========" << endl;
    pauseAtEnd();
    return 0;
}
