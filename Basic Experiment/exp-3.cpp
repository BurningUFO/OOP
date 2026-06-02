#include <clocale>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-3.cpp" -o "exp-3.exe"
 * 运行:
 *   .\exp-3.exe
 */

using namespace std;

/*
 * 基础实验 3：交通工具继承与派生
 *
 * 课程知识点对应：
 * 1. 继承：Car 和 Ship 继承 Vehicle，Truck 又继承 Car。
 * 2. protected：name 和 fuelTankCapacity 对派生类可见，对类外不可见，体现访问控制。
 * 3. 构造/析构顺序：创建派生类对象时先构造基类，再构造派生类；析构顺序相反。
 * 4. 同名函数：各派生类都实现 calcFuelConsumption，但本实验 3 中它不是虚函数，
 *    因此这里主要展示继承和函数隐藏，真正的动态多态在实验 5.1 中对比。
 *
 * 
 * - Truck 是一种 Car，也是一种 Vehicle，使用继承符合 is-a 关系。
 * - fuelPer100Km 放在 Car 的 protected 中，是为了 Truck 可以复用汽车的百公里油耗字段。
 */

namespace {
// 按题目要求观察构造析构顺序；设置 NO_PAUSE 可跳过暂停。
void pauseForObservation() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}
}

class Vehicle {
protected:
    // protected 成员不能被普通外部代码直接访问，但派生类成员函数可以访问。
    string name;
    double fuelTankCapacity;

public:
    // 基类构造函数负责初始化所有交通工具共有信息。
    Vehicle(const string& vehicle_name, double tank_capacity)
        : name(vehicle_name), fuelTankCapacity(tank_capacity) {
        cout << "[构造 Vehicle] 名称: " << name
             << "，油箱容量: " << fuelTankCapacity
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 本实验 3 没有通过基类指针 delete 派生对象，因此析构函数不要求 virtual；
    // 到实验 5.1 会进一步说明多态基类析构函数为什么通常应为 virtual。
    ~Vehicle() {
        cout << "[析构 Vehicle] 名称: " << name
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    string getName() const {
        return name;
    }

    double getFuelTankCapacity() const {
        return fuelTankCapacity;
    }

    // 题目说基类包含该函数但无具体实现；这里只声明不在基类中使用。
    // 具体油耗公式由 Car、Ship、Truck 各自实现。
    double calcFuelConsumption(double distance) const;
};

// Car 公有继承 Vehicle，表示“汽车是一种交通工具”。
class Car : public Vehicle {
protected:
    double fuelPer100Km;

public:
    // 派生类构造函数通过初始化列表调用基类构造函数，先完成 Vehicle 部分初始化。
    Car(const string& car_name, double tank_capacity, double fuel_consumption)
        : Vehicle(car_name, tank_capacity), fuelPer100Km(fuel_consumption) {
        cout << "[构造 Car] 名称: " << name
             << "，百公里油耗: " << fuelPer100Km
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    ~Car() {
        cout << "[析构 Car] 名称: " << name
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 汽车按百公里油耗计算：油耗 = 百公里油耗 * 公里数 / 100。
    double calcFuelConsumption(double distance_km) const {
        return fuelPer100Km * distance_km / 100.0;
    }
};

// Ship 与 Car 都是 Vehicle 的派生类，但油耗单位不同。
class Ship : public Vehicle {
private:
    double fuelPerNauticalMile;

public:
    Ship(const string& ship_name, double tank_capacity, double fuel_consumption)
        : Vehicle(ship_name, tank_capacity), fuelPerNauticalMile(fuel_consumption) {
        cout << "[构造 Ship] 名称: " << name
             << "，每海里油耗: " << fuelPerNauticalMile
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    ~Ship() {
        cout << "[析构 Ship] 名称: " << name
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 轮船按每海里油耗计算：油耗 = 每海里油耗 * 海里数。
    double calcFuelConsumption(double distance_nm) const {
        return fuelPerNauticalMile * distance_nm;
    }
};

// Truck 继承 Car，复用汽车的油箱容量和百公里油耗，并额外增加载重限制。
class Truck : public Car {
private:
    double loadLimit;

public:
    Truck(const string& truck_name, double tank_capacity, double fuel_consumption, double load_limit)
        : Car(truck_name, tank_capacity, fuel_consumption), loadLimit(load_limit) {
        cout << "[构造 Truck] 名称: " << name
             << "，载重限制: " << loadLimit << " 吨"
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    ~Truck() {
        cout << "[析构 Truck] 名称: " << name
             << "，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 本实验中卡车油耗公式与 Car 相同；额外的载重字段用于展示派生类扩展属性。
    double calcFuelConsumption(double distance_km) const {
        return fuelPer100Km * distance_km / 100.0;
    }

    double getLoadLimit() const {
        return loadLimit;
    }
};

void printCarFuelInfo(const Car& car, double distance_km) {
    double fuel = car.calcFuelConsumption(distance_km);
    cout << car.getName() << " 行驶 " << distance_km << " 公里需要油耗 "
         << fuel << " 升，油箱容量为 " << car.getFuelTankCapacity() << " 升。" << endl;
}

void printShipFuelInfo(const Ship& ship, double distance_nm) {
    double fuel = ship.calcFuelConsumption(distance_nm);
    cout << ship.getName() << " 航行 " << distance_nm << " 海里需要油耗 "
         << fuel << " 升，油箱容量为 " << ship.getFuelTankCapacity() << " 升。" << endl;
}

void printTruckFuelInfo(const Truck& truck, double distance_km) {
    double fuel = truck.calcFuelConsumption(distance_km);
    cout << truck.getName() << " 行驶 " << distance_km << " 公里需要油耗 "
         << fuel << " 升，油箱容量为 " << truck.getFuelTankCapacity()
         << " 升，载重限制为 " << truck.getLoadLimit() << " 吨。" << endl;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");
    cout << fixed << setprecision(2);

    cout << "========== 实验 3：交通工具 ==========" << endl;
    cout << "请通过暂停观察构造与析构顺序：Vehicle -> Car/Ship -> Truck，析构顺序相反。" << endl;

    {
        cout << "\n【创建对象】" << endl;
        // 构造顺序：
        // Car 的构造顺序：Vehicle -> Car
        // Ship 的构造顺序：Vehicle -> Ship
        // Truck 的构造顺序：Vehicle -> Car -> Truck
        Car car("家用汽车", 50.0, 8.2);
        Ship ship("近海轮船", 3000.0, 18.5);
        Truck truck("重型卡车", 220.0, 26.0, 15.0);

        cout << "\n【油耗计算】" << endl;
        printCarFuelInfo(car, 120.0);
        printCarFuelInfo(car, 350.0);

        printShipFuelInfo(ship, 30.0);
        printShipFuelInfo(ship, 80.0);

        printTruckFuelInfo(truck, 120.0);
        printTruckFuelInfo(truck, 500.0);

        cout << "\n即将离开作用域，请观察析构顺序。" << endl;
        pauseForObservation();
    }

    cout << "\n========== 实验结束 ==========" << endl;
    return 0;
}
