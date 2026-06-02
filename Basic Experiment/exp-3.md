下面做 **第四份源码级验收准备：基础实验 3 `exp-3.cpp`——交通工具继承与派生**。

这份实验是基础实验中第一次系统考察 **继承、派生、访问控制、构造/析构顺序、基类与派生类关系、同名函数隐藏** 的题目。题目要求声明基类 `Vehicle`，派生出 `Car` 和 `Ship`，再从 `Car` 派生出 `Truck`，并实现各类的构造函数、析构函数和油耗计算函数，观察构造/析构调用次序。

你的源码注释已经把这份实验定位得很清楚：`Car` 和 `Ship` 继承 `Vehicle`，`Truck` 继承 `Car`；`name` 和 `fuelTankCapacity` 使用 `protected`；本实验中的 `calcFuelConsumption` 不是虚函数，因此主要展示继承、派生、构造析构顺序和函数隐藏，真正的动态多态放到实验 5.1 中对比。

------

# 基础实验 3 源码级验收准备

## 1. 实验定位

文件：

```text
Basic Experiment/exp-3.cpp
```

实验主题：

```text
交通工具继承与派生
```

本实验核心目标不是单纯算几个油耗结果，而是证明你理解：

```text
基类和派生类
public 继承
protected 成员
is-a 关系
派生类构造函数如何调用基类构造函数
构造顺序和析构顺序
派生类如何扩展新属性
派生类如何重新实现同名成员函数
非虚函数和虚函数的区别预备
```

第 5 份教学文档中明确说明，继承与派生是“保持已有类的特性，并在其基础上产生新的类”；已有类是基类，新类是派生类；继承的目的是代码重用，派生的目的是在已有程序基础上改造以解决新问题。文档也强调，public 继承中派生类成员函数可以访问基类的 public 和 protected 成员，但不能访问 private 成员。

------

# 2. 题目要求与源码实现对照表

| 题目要求                                     | 源码实现                                                     | 验收说明                             |
| -------------------------------------------- | ------------------------------------------------------------ | ------------------------------------ |
| 声明基类 `Vehicle`                           | `class Vehicle`                                              | 抽象所有交通工具共有信息             |
| `Vehicle` 包含油耗计算函数                   | `double calcFuelConsumption(double distance) const;`         | 基类中声明，具体公式由派生类实现     |
| 从 `Vehicle` 派生 `Car`                      | `class Car : public Vehicle`                                 | 汽车是一种交通工具                   |
| 从 `Vehicle` 派生 `Ship`                     | `class Ship : public Vehicle`                                | 轮船是一种交通工具                   |
| 从 `Car` 派生 `Truck`                        | `class Truck : public Car`                                   | 卡车是一种汽车，也是一种交通工具     |
| `Car` 属性：油箱容量、百公里油耗             | 基类 `fuelTankCapacity` + `Car::fuelPer100Km`                | 复用基类油箱容量，派生类增加油耗字段 |
| `Ship` 属性：油箱容量、每海里油耗            | 基类 `fuelTankCapacity` + `Ship::fuelPerNauticalMile`        | 轮船油耗单位不同                     |
| `Truck` 属性：油箱容量、百公里油耗、载重限制 | 继承 `Car` 的油耗字段 + `loadLimit`                          | 在汽车基础上扩展载重属性             |
| 实现构造函数和析构函数                       | 各类均有构造/析构输出                                        | 用于观察调用顺序                     |
| 实现各类油耗计算                             | `Car::calcFuelConsumption`、`Ship::calcFuelConsumption`、`Truck::calcFuelConsumption` | 三类根据不同规则计算                 |
| 创建对象并测试                               | `Car car`、`Ship ship`、`Truck truck`                        | 观察构造和析构顺序                   |
| 输出不同行驶里程下油耗                       | `printCarFuelInfo`、`printShipFuelInfo`、`printTruckFuelInfo` | 函数封装展示结果                     |

------

# 3. 程序整体结构

你的程序可以按这个继承树讲：

```text
Vehicle
  ├── Car
  │     └── Truck
  └── Ship
```

对应现实关系：

```text
Car 是一种 Vehicle
Ship 是一种 Vehicle
Truck 是一种 Car
Truck 也是一种 Vehicle
```

源码结构：

```text
Vehicle 类
  protected:
    name
    fuelTankCapacity
  public:
    构造函数
    析构函数
    getName()
    getFuelTankCapacity()
    calcFuelConsumption() 声明

Car 类 : public Vehicle
  protected:
    fuelPer100Km
  public:
    构造函数
    析构函数
    calcFuelConsumption()

Ship 类 : public Vehicle
  private:
    fuelPerNauticalMile
  public:
    构造函数
    析构函数
    calcFuelConsumption()

Truck 类 : public Car
  private:
    loadLimit
  public:
    构造函数
    析构函数
    calcFuelConsumption()
    getLoadLimit()
```

验收时可以先整体概括：

> 这个实验我用继承表示交通工具之间的 is-a 关系。`Vehicle` 是所有交通工具的基类，保存名称和油箱容量等共同属性；`Car` 和 `Ship` 是不同交通工具，分别实现不同油耗计算方式；`Truck` 是一种特殊的汽车，复用 `Car` 的百公里油耗字段，并增加载重限制。

------

# 4. 核心代码讲解

## 4.1 `Vehicle` 基类：抽象共同属性

源码核心：

```cpp
class Vehicle {
protected:
    string name;
    double fuelTankCapacity;

public:
    Vehicle(const string& vehicle_name, double tank_capacity)
        : name(vehicle_name), fuelTankCapacity(tank_capacity) {}

    ~Vehicle() {}

    string getName() const {
        return name;
    }

    double getFuelTankCapacity() const {
        return fuelTankCapacity;
    }

    double calcFuelConsumption(double distance) const;
};
```

`Vehicle` 表示“交通工具”这个更一般的概念。它抽取了不同交通工具共有的信息：

```text
名称 name
油箱容量 fuelTankCapacity
```

这就是继承中的“把公共部分放到基类”。

### 老师可能问：为什么要设计 `Vehicle` 基类？

答：

> 因为汽车、轮船、卡车都属于交通工具，都有名称和油箱容量等共同属性。把这些共同属性放在 `Vehicle` 基类中，派生类可以复用，避免在每个类中重复定义。

------

## 4.2 为什么 `name` 和 `fuelTankCapacity` 是 `protected`

源码：

```cpp
protected:
    string name;
    double fuelTankCapacity;
```

这非常适合验收追问。

`protected` 的含义是：

```text
类外不能直接访问
派生类成员函数可以访问
```

所以派生类中可以写：

```cpp
cout << name;
```

但是外部不能写：

```cpp
car.name = "xxx";   // 不允许
```

第 5 份教学文档说明，public 继承中派生类成员函数可以直接访问基类的 public 和 protected 成员，但不能访问基类 private 成员；类外通过派生类对象只能访问 public 成员。

### 老师可能问：为什么这里不用 `private`？

答：

> 如果 `name` 和 `fuelTankCapacity` 是 `private`，派生类 `Car`、`Ship`、`Truck` 就不能直接访问它们。而这些字段是派生类输出和计算时需要复用的公共属性，所以设为 `protected`，让派生类可以访问，但类外仍然不能随意修改。

### 老师可能问：为什么不用 `public`？

答：

> 如果设为 `public`，类外代码可以随便修改名称和油箱容量，破坏对象状态。`protected` 比 `public` 更安全，既支持派生类复用，又避免外部直接访问。

------

## 4.3 `Vehicle` 构造函数：初始化共同部分

源码：

```cpp
Vehicle(const string& vehicle_name, double tank_capacity)
    : name(vehicle_name), fuelTankCapacity(tank_capacity) {
    cout << "[构造 Vehicle] 名称: " << name
         << "，油箱容量: " << fuelTankCapacity
         << "，对象地址: " << this << endl;
    pauseForObservation();
}
```

基类构造函数负责初始化所有交通工具共有的成员：

```text
name
fuelTankCapacity
```

派生类对象创建时，基类部分必须先被构造。

### 老师可能问：创建 `Car` 对象时，`Vehicle` 构造函数会不会调用？

答：

> 会。`Car` 继承自 `Vehicle`，所以 `Car` 对象中包含一个 `Vehicle` 基类部分。创建 `Car` 对象时，先调用 `Vehicle` 构造函数初始化基类部分，然后再执行 `Car` 构造函数。

教学文档中也说明，派生类构造函数执行时，基类构造函数会自动执行，派生类构造函数需要向基类构造函数传递参数。

------

## 4.4 `Vehicle` 析构函数：为什么当前没有写 virtual

源码注释写得很关键：

```cpp
// 本实验 3 没有通过基类指针 delete 派生对象，因此析构函数不要求 virtual；
// 到实验 5.1 会进一步说明多态基类析构函数为什么通常应为 virtual。
~Vehicle() {
    ...
}
```

这说明你知道虚析构函数的适用场景。

当前实验中对象是这样创建的：

```cpp
Car car(...);
Ship ship(...);
Truck truck(...);
```

它们都是局部对象，不是：

```cpp
Vehicle* p = new Car(...);
delete p;
```

所以当前实验没有“通过基类指针删除派生类对象”的风险。

### 老师可能问：基类析构函数为什么没有写 `virtual`？

答：

> 本实验没有通过 `Vehicle*` 指针删除 `Car`、`Ship` 或 `Truck` 对象，所以不写 `virtual` 不影响当前程序的析构顺序。这里主要观察普通继承对象的构造析构。如果后续使用基类指针管理派生类对象，并且通过 `delete Vehicle*` 删除对象，就应该把基类析构函数声明为 `virtual`，这个在实验 5.1 中会进一步演示。

这个回答非常重要，说明你不是漏写，而是知道场景。

------

# 5. `Car` 类：public 继承 `Vehicle`

源码：

```cpp
class Car : public Vehicle {
protected:
    double fuelPer100Km;

public:
    Car(const string& car_name, double tank_capacity, double fuel_consumption)
        : Vehicle(car_name, tank_capacity), fuelPer100Km(fuel_consumption) {}

    ~Car() {}

    double calcFuelConsumption(double distance_km) const {
        return fuelPer100Km * distance_km / 100.0;
    }
};
```

`Car : public Vehicle` 表示：

```text
Car 是一种 Vehicle
```

这是 public 继承最典型的用法。

### 老师可能问：为什么这里用 public 继承？

答：

> 因为汽车是一种交通工具，符合 is-a 关系。public 继承表示派生类对象可以作为基类对象使用，同时保留基类 public 接口，例如 `getName()` 和 `getFuelTankCapacity()`。

教学文档中说明，从某个基类 public 派生出来的派生类对象，可以作为基类对象使用；基类指针也可以指向派生类对象。

------

## 5.1 `Car` 构造函数：初始化列表调用基类构造

源码：

```cpp
Car(const string& car_name, double tank_capacity, double fuel_consumption)
    : Vehicle(car_name, tank_capacity), fuelPer100Km(fuel_consumption) {
    ...
}
```

这里的初始化顺序是：

```text
先调用 Vehicle(car_name, tank_capacity)
再初始化 fuelPer100Km
最后执行 Car 构造函数体
```

### 老师可能问：为什么 `Car` 构造函数初始化列表里要写 `Vehicle(car_name, tank_capacity)`？

答：

> 因为 `Car` 对象中包含 `Vehicle` 基类部分，基类部分应该由基类构造函数初始化。`Vehicle(car_name, tank_capacity)` 就是把汽车名称和油箱容量传给基类构造函数。

### 老师可能问：如果不写会怎样？

答：

> 如果不显式调用基类构造函数，编译器会尝试调用基类默认构造函数。但 `Vehicle` 没有无参默认构造函数，所以会编译失败。因此派生类必须在初始化列表中调用合适的基类构造函数。

------

## 5.2 `Car::calcFuelConsumption`

源码：

```cpp
double calcFuelConsumption(double distance_km) const {
    return fuelPer100Km * distance_km / 100.0;
}
```

公式：

```text
汽车油耗 = 百公里油耗 × 行驶公里数 / 100
```

例如百公里油耗 8.2 L，行驶 120 km：

```text
8.2 × 120 / 100 = 9.84 L
```

### 老师可能问：为什么函数后面加 `const`？

答：

> 计算油耗只读取对象的油耗字段和传入距离，不修改汽车对象状态，所以声明为 `const` 成员函数。

------

# 6. `Ship` 类：另一种 `Vehicle` 派生类

源码：

```cpp
class Ship : public Vehicle {
private:
    double fuelPerNauticalMile;

public:
    Ship(const string& ship_name, double tank_capacity, double fuel_consumption)
        : Vehicle(ship_name, tank_capacity), fuelPerNauticalMile(fuel_consumption) {}

    ~Ship() {}

    double calcFuelConsumption(double distance_nm) const {
        return fuelPerNauticalMile * distance_nm;
    }
};
```

`Ship` 和 `Car` 同级，都继承 `Vehicle`，但油耗公式不同：

```text
轮船油耗 = 每海里油耗 × 航行海里数
```

### 老师可能问：为什么 `Ship` 不继承 `Car`？

答：

> 因为轮船不是汽车。它们都属于交通工具，所以都继承 `Vehicle`。`Ship` 的油耗单位是每海里油耗，和汽车的百公里油耗不同，因此单独从 `Vehicle` 派生更合理。

### 老师可能问：`Ship` 的 `fuelPerNauticalMile` 为什么是 private？

答：

> 这个成员只服务于 `Ship` 自己的油耗计算，没有后续派生类需要直接访问，所以设为 `private` 更符合封装原则。

------

# 7. `Truck` 类：从 `Car` 派生

源码：

```cpp
class Truck : public Car {
private:
    double loadLimit;

public:
    Truck(const string& truck_name, double tank_capacity, double fuel_consumption, double load_limit)
        : Car(truck_name, tank_capacity, fuel_consumption), loadLimit(load_limit) {}

    ~Truck() {}

    double calcFuelConsumption(double distance_km) const {
        return fuelPer100Km * distance_km / 100.0;
    }

    double getLoadLimit() const {
        return loadLimit;
    }
};
```

`Truck` 继承 `Car`，表示：

```text
Truck 是一种 Car
Car 是一种 Vehicle
所以 Truck 也是一种 Vehicle
```

它复用了 `Car` 中的：

```text
name
fuelTankCapacity
fuelPer100Km
```

并新增：

```text
loadLimit
```

### 老师可能问：为什么 `Truck` 继承 `Car`，不是直接继承 `Vehicle`？

答：

> 因为卡车本质上是一种汽车，和汽车一样使用百公里油耗计算方式，所以继承 `Car` 可以复用汽车的油耗字段 `fuelPer100Km` 和共同逻辑。它在此基础上新增载重限制 `loadLimit`，体现派生类扩展新属性。

### 老师可能问：为什么 `fuelPer100Km` 在 `Car` 中是 protected？

答：

> 因为 `Truck` 继承自 `Car`，需要复用百公里油耗字段来计算油耗。如果 `fuelPer100Km` 是 private，`Truck` 不能直接访问；如果是 public，类外也能随便改。protected 正好允许派生类访问，但不暴露给外部。

------

# 8. 构造函数调用顺序

源码 `main()` 中：

```cpp
Car car("家用汽车", 50.0, 8.2);
Ship ship("近海轮船", 3000.0, 18.5);
Truck truck("重型卡车", 220.0, 26.0, 15.0);
```

## 8.1 创建 `Car` 对象

构造顺序：

```text
Vehicle 构造
Car 构造
```

因为 `Car` 继承 `Vehicle`。

## 8.2 创建 `Ship` 对象

构造顺序：

```text
Vehicle 构造
Ship 构造
```

因为 `Ship` 继承 `Vehicle`。

## 8.3 创建 `Truck` 对象

构造顺序：

```text
Vehicle 构造
Car 构造
Truck 构造
```

因为继承链是：

```text
Vehicle -> Car -> Truck
```

教学文档中明确给出派生类对象构造顺序：先调用基类构造函数，再调用成员对象构造函数，最后执行派生类构造函数体。对于继承链，就是从最顶层基类一路构造到最具体派生类。

### 老师可能问：创建 `Truck` 时为什么先构造 `Vehicle`，再构造 `Car`，最后构造 `Truck`？

答：

> 因为 `Truck` 对象内部包含 `Car` 部分，而 `Car` 部分又包含 `Vehicle` 部分。对象必须先把最基础的基类部分构造好，再构造中间派生类部分，最后构造最具体的 `Truck` 部分。

------

# 9. 析构函数调用顺序

析构顺序和构造顺序相反。

## 9.1 销毁 `Car`

```text
Car 析构
Vehicle 析构
```

## 9.2 销毁 `Ship`

```text
Ship 析构
Vehicle 析构
```

## 9.3 销毁 `Truck`

```text
Truck 析构
Car 析构
Vehicle 析构
```

并且 `main()` 中三个对象都在同一个局部代码块中：

```cpp
{
    Car car(...);
    Ship ship(...);
    Truck truck(...);
}
```

创建顺序是：

```text
car -> ship -> truck
```

离开作用域时局部对象析构顺序相反：

```text
truck -> ship -> car
```

因此完整析构顺序通常是：

```text
Truck 析构
Car 析构
Vehicle 析构

Ship 析构
Vehicle 析构

Car 析构
Vehicle 析构
```

### 老师可能问：为什么先析构 `truck`？

答：

> `car`、`ship`、`truck` 是同一作用域中的局部对象，构造顺序是先 `car`，再 `ship`，再 `truck`。离开作用域时，局部对象按构造相反顺序析构，所以先析构 `truck`，再析构 `ship`，最后析构 `car`。

### 老师可能问：为什么 `Truck` 析构后还会看到 `Car` 和 `Vehicle` 析构？

答：

> 因为 `Truck` 继承自 `Car`，`Car` 又继承自 `Vehicle`。销毁 `Truck` 对象时，要先销毁最具体的 `Truck` 部分，再销毁它的 `Car` 基类部分，最后销毁 `Vehicle` 基类部分。

------

# 10. 油耗输出函数：为什么用引用参数

源码中有三个辅助函数：

```cpp
void printCarFuelInfo(const Car& car, double distance_km)
void printShipFuelInfo(const Ship& ship, double distance_nm)
void printTruckFuelInfo(const Truck& truck, double distance_km)
```

它们都使用：

```cpp
const 类名&
```

原因：

```text
引用避免拷贝对象
const 保证函数不修改对象
```

例如：

```cpp
void printCarFuelInfo(const Car& car, double distance_km) {
    double fuel = car.calcFuelConsumption(distance_km);
    cout << car.getName() << ...
}
```

### 老师可能问：为什么参数用 `const Car&`，不是 `Car car`？

答：

> 如果按值传递，会复制整个 `Car` 对象，可能产生不必要的构造和析构。这里函数只读取对象信息并输出，不修改对象，所以用 `const Car&` 更高效、更安全。

------

# 11. 非虚函数、函数隐藏与实验 5.1 的衔接

源码注释中特别说明：

```cpp
// 各派生类都实现 calcFuelConsumption，但本实验 3 中它不是虚函数，
// 因此这里主要展示继承和函数隐藏，真正的动态多态在实验 5.1 中对比。
```

这是非常重要的验收点。

当前实验里，你调用油耗函数是这样：

```cpp
printCarFuelInfo(car, 120.0);
printShipFuelInfo(ship, 30.0);
printTruckFuelInfo(truck, 120.0);
```

每个函数的参数类型都是具体类：

```text
Car&
Ship&
Truck&
```

所以会直接调用对应类的 `calcFuelConsumption`。

但是如果写成：

```cpp
Vehicle* p = &car;
p->calcFuelConsumption(120);
```

由于本实验的 `calcFuelConsumption` 不是 `virtual`，通过基类指针调用时不会发生运行时多态。实验 5.1 会专门对比这个问题。

### 老师可能问：这份实验有没有体现多态？

答：

> 这份实验主要体现继承和派生，还没有真正体现运行时多态。虽然派生类都有同名的 `calcFuelConsumption`，但它不是虚函数，所以通过基类指针调用时不会动态绑定。真正的虚函数多态在实验 5.1 中通过 `virtual` 和基类指针数组进行对比。

### 老师可能问：派生类中的 `calcFuelConsumption` 是重写吗？

答：

> 严格说，在本实验中基类函数不是虚函数，所以派生类的同名函数主要是隐藏基类同名函数，不是运行时多态意义上的虚函数重写。如果基类把该函数声明为 `virtual`，派生类再提供相同签名函数，才构成虚函数重写。

------

# 12. 关于 `Vehicle::calcFuelConsumption` 只声明未定义

源码中：

```cpp
double calcFuelConsumption(double distance) const;
```

在 `Vehicle` 中只有声明，没有定义。

这是潜在追问点。当前程序能正常编译的原因是：没有直接调用 `Vehicle::calcFuelConsumption`。调用的都是 `Car`、`Ship`、`Truck` 中的同名函数。

### 老师可能问：`Vehicle::calcFuelConsumption` 只声明没有定义，为什么不报错？

答：

> 因为当前程序没有真正调用基类版本的 `Vehicle::calcFuelConsumption`。编译阶段只需要知道声明，链接阶段只有当某个函数被实际调用时才需要找到定义。当前调用的是派生类版本，所以不会触发链接错误。

### 老师可能追问：这样设计有没有风险？

答：

> 有。如果将来通过 `Vehicle` 对象或 `Vehicle*` 调用基类版本，就会出现链接错误。更合理的设计有两种：一种是给基类函数提供默认实现；另一种是把它声明为纯虚函数 `= 0`，让 `Vehicle` 成为抽象类。实验 5.1 会进一步演示虚函数和抽象类。

------

# 13. 知识点映射表

| 课程章节      | 知识点                     | 源码体现                                                     | 验收讲法                   |
| ------------- | -------------------------- | ------------------------------------------------------------ | -------------------------- |
| 03 类与对象   | 类和封装                   | `Vehicle`、`Car`、`Ship`、`Truck`                            | 把交通工具抽象成类         |
| 04 程序结构   | `const` 成员函数           | `getName()`、`getFuelTankCapacity()`、`calcFuelConsumption()` | 只读函数不修改对象         |
| 04 程序结构   | 对象生存期                 | `main` 中局部代码块                                          | 离开作用域自动析构         |
| 05 继承与派生 | 基类与派生类               | `Vehicle -> Car/Ship -> Truck`                               | 交通工具 is-a 关系         |
| 05 继承与派生 | public 继承                | `class Car : public Vehicle`                                 | 派生类是一种基类           |
| 05 访问控制   | protected                  | `name`、`fuelTankCapacity`、`fuelPer100Km`                   | 派生类可访问，类外不可访问 |
| 05 派生类构造 | 初始化列表调用基类构造     | `: Vehicle(...)`、`: Car(...)`                               | 初始化继承来的基类部分     |
| 05 构造顺序   | 基类先构造                 | `Vehicle -> Car -> Truck`                                    | 先基础后具体               |
| 05 析构顺序   | 派生类先析构               | `Truck -> Car -> Vehicle`                                    | 析构与构造相反             |
| 05 同名隐藏   | 非虚 `calcFuelConsumption` | 派生类同名函数隐藏基类函数                                   | 本实验不是动态多态         |
| 07 命名空间   | 匿名命名空间               | `namespace { pauseForObservation() }`                        | 辅助函数只在本文件可见     |

------

# 14. 现场演示建议

## 14.1 编译方式

Windows MinGW：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic exp-3.cpp -o exp-3.exe
```

运行：

```bash
.\exp-3.exe
```

源码包含：

```cpp
#include <windows.h>
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
system("pause");
```

所以更适合 Windows 控制台环境。跨平台时需要移除 Windows 相关代码。

------

## 14.2 跳过暂停的方式

源码支持：

```cpp
NO_PAUSE
```

如果现场演示不想每次构造/析构都暂停，可以设置：

CMD：

```bash
set NO_PAUSE=1
exp-3.exe
```

PowerShell：

```powershell
$env:NO_PAUSE=1
.\exp-3.exe
```

答辩时可以说：

> 为了观察构造和析构顺序，我保留了暂停；如果现场时间紧，可以设置 `NO_PAUSE` 环境变量跳过暂停。

------

## 14.3 推荐现场关注输出

创建对象时应关注顺序：

```text
Car:
[构造 Vehicle]
[构造 Car]

Ship:
[构造 Vehicle]
[构造 Ship]

Truck:
[构造 Vehicle]
[构造 Car]
[构造 Truck]
```

离开作用域时关注顺序：

```text
Truck:
[析构 Truck]
[析构 Car]
[析构 Vehicle]

Ship:
[析构 Ship]
[析构 Vehicle]

Car:
[析构 Car]
[析构 Vehicle]
```

油耗结果可简单核对：

```text
Car: 8.2 * 120 / 100 = 9.84
Ship: 18.5 * 30 = 555.00
Truck: 26.0 * 120 / 100 = 31.20
```

------

# 15. 现场讲解稿

你可以按下面这段直接讲：

> 这个实验主要体现继承和派生。我设计了一个基类 `Vehicle` 表示交通工具，里面保存所有交通工具共有的属性：名称和油箱容量。
>
> `Car` 和 `Ship` 都 public 继承 `Vehicle`，因为汽车和轮船都是交通工具；`Truck` 又继承 `Car`，因为卡车是一种汽车，它复用汽车的百公里油耗字段，并扩展了载重限制。
>
> `Vehicle` 中的 `name` 和 `fuelTankCapacity` 使用 `protected`，这样派生类可以访问，但类外不能直接修改，比 public 更安全。
>
> 创建派生类对象时，构造顺序是先基类再派生类。例如创建 `Truck` 时，先构造 `Vehicle`，再构造 `Car`，最后构造 `Truck`。析构顺序相反，先析构 `Truck`，再析构 `Car`，最后析构 `Vehicle`。
>
> 本实验中的 `calcFuelConsumption` 不是虚函数，所以这里主要展示继承和同名函数隐藏，不是动态多态。真正通过基类指针动态调用派生类版本的情况，我在实验 5.1 中用虚函数专门对比。

------

# 16. 老师高频追问与标准回答

## 问题 1：这道题哪里体现继承？

答：

> `Car` 和 `Ship` public 继承 `Vehicle`，`Truck` public 继承 `Car`。这形成了 `Vehicle -> Car/Ship -> Truck` 的类层次结构，体现了继承与派生。

------

## 问题 2：为什么要有 `Vehicle` 基类？

答：

> 因为汽车、轮船、卡车都有名称和油箱容量等共同属性。把共同部分放到基类 `Vehicle` 中，派生类可以复用，减少重复代码。

------

## 问题 3：为什么 `Car` 和 `Ship` 都继承 `Vehicle`？

答：

> 因为汽车和轮船都是交通工具，符合 is-a 关系，所以用 public 继承表示“派生类是一种基类”。

------

## 问题 4：为什么 `Truck` 继承 `Car`？

答：

> 因为卡车是一种汽车，也使用百公里油耗计算方式。继承 `Car` 可以复用汽车已有的油耗字段和逻辑，再增加载重限制。

------

## 问题 5：什么是 public 继承？

答：

> public 继承表示派生类是一种基类。基类的 public 成员在派生类中仍然是 public，protected 仍然是 protected，类外可以通过派生类对象访问继承来的 public 接口。

------

## 问题 6：为什么成员变量 `name` 和 `fuelTankCapacity` 是 protected？

答：

> 因为它们是基类的共同属性，派生类需要访问它们进行输出或计算；但不希望类外随便修改，所以设为 protected。这样派生类能访问，外部不能直接访问。

------

## 问题 7：派生类能不能访问基类 private 成员？

答：

> 不能。派生类成员函数只能直接访问基类 public 和 protected 成员，不能直接访问 private 成员。private 只能由基类自己的成员函数访问。

------

## 问题 8：创建 `Car` 对象时构造顺序是什么？

答：

> 先调用 `Vehicle` 构造函数初始化基类部分，再执行 `Car` 构造函数初始化汽车特有成员。

------

## 问题 9：创建 `Truck` 对象时构造顺序是什么？

答：

> `Truck` 的继承链是 `Vehicle -> Car -> Truck`，所以构造顺序是先 `Vehicle`，再 `Car`，最后 `Truck`。

------

## 问题 10：析构顺序是什么？

答：

> 析构顺序和构造顺序相反。`Truck` 对象销毁时，先执行 `Truck` 析构，再执行 `Car` 析构，最后执行 `Vehicle` 析构。

------

## 问题 11：为什么 `Truck` 析构后还会调用 `Car` 和 `Vehicle` 析构？

答：

> 因为 `Truck` 对象中包含 `Car` 基类部分，而 `Car` 又包含 `Vehicle` 基类部分。整个对象销毁时，各层基类部分也要依次销毁。

------

## 问题 12：为什么派生类构造函数要在初始化列表中调用基类构造函数？

答：

> 因为派生类对象中包含基类部分，基类部分应该由基类构造函数初始化。初始化列表中的 `Vehicle(...)` 或 `Car(...)` 就是向基类构造函数传参。

------

## 问题 13：`Car::calcFuelConsumption` 的公式是什么？

答：

> 汽车按百公里油耗计算，所以公式是：`百公里油耗 × 行驶公里数 / 100`。

------

## 问题 14：`Ship::calcFuelConsumption` 的公式是什么？

答：

> 轮船按每海里油耗计算，所以公式是：`每海里油耗 × 航行海里数`。

------

## 问题 15：`Truck::calcFuelConsumption` 为什么和 `Car` 类似？

答：

> 本实验中卡车也按百公里油耗计算，所以公式和汽车相同。`Truck` 额外增加了载重限制，用来展示派生类在基类基础上扩展新属性。

------

## 问题 16：这道题有没有多态？

答：

> 本实验主要展示继承和派生，还没有真正体现运行时多态。因为 `calcFuelConsumption` 不是虚函数，通过基类指针调用时不会动态绑定。虚函数多态会在实验 5.1 中专门演示。

------

## 问题 17：派生类的 `calcFuelConsumption` 是重写吗？

答：

> 在本实验中严格说不是虚函数重写，而是派生类定义了同名函数，隐藏了基类同名函数。只有基类函数声明为 `virtual`，派生类同签名函数才构成运行时多态意义上的重写。

------

## 问题 18：为什么 `Vehicle::calcFuelConsumption` 只有声明没有定义也能运行？

答：

> 因为当前程序没有直接调用基类版本的 `Vehicle::calcFuelConsumption`，调用的都是 `Car`、`Ship`、`Truck` 的版本。如果将来通过 `Vehicle` 对象或基类指针调用基类版本，就需要给它定义，或者把它设计成纯虚函数。

------

## 问题 19：为什么基类析构函数没有写 virtual？

答：

> 当前实验没有通过 `Vehicle*` 删除派生类对象，所以不写 virtual 不影响当前结果。如果将来使用基类指针管理派生类对象，并通过 `delete` 删除，就应该把基类析构函数写成 virtual，避免析构不完整。

------

## 问题 20：`const Car&` 参数有什么好处？

答：

> 引用避免复制对象，`const` 保证函数不会修改对象。打印油耗信息时只需要读取对象状态，所以用 `const 引用` 更合适。

------

# 17. 验收风险点与修正建议

| 风险点                                      | 当前源码情况                                              | 验收时怎么说                                         | 是否必须改                     |
| ------------------------------------------- | --------------------------------------------------------- | ---------------------------------------------------- | ------------------------------ |
| Windows 依赖                                | 使用 `windows.h`、`SetConsoleOutputCP`、`system("pause")` | 为 Windows 控制台中文显示和观察构造析构服务          | Windows 验收不必改；跨平台需改 |
| `Vehicle::calcFuelConsumption` 只声明未定义 | 当前未直接调用基类版本                                    | 本实验按题目说基类无具体实现；若要更规范可改纯虚函数 | 不必改，但要能解释             |
| 基类析构非 virtual                          | 当前没有基类指针 delete 派生对象                          | 实验 5.1 再讲虚析构；当前场景不影响                  | 不必改                         |
| 没有真正动态多态                            | 本实验非虚函数                                            | 本实验重点是继承和构造析构，虚函数在 5.1 展开        | 不必改                         |
| `fuelPer100Km` 为 protected                 | 为了 `Truck` 复用                                         | 可解释为派生类访问需求                               | 合理                           |
| 没有输入用户数据                            | 对象参数写死                                              | 题目要求创建对象并计算不同行驶里程，当前满足         | 不必改                         |
| `Truck` 油耗没有考虑载重                    | 本实验公式与 Car 相同                                     | 题目只要求载重限制属性；如扩展可根据载重修正油耗     | 不必改                         |

------

# 18. 可选优化说明

如果老师问“这份代码还能怎么优化”，可以答：

> 可以把 `Vehicle::calcFuelConsumption` 改成纯虚函数，让 `Vehicle` 成为抽象类，这样就明确表示交通工具本身不提供具体油耗公式，必须由具体派生类实现。也可以把 `Vehicle` 析构函数改成 `virtual`，为后续通过基类指针管理派生类对象做准备。不过本实验 3 主要要求观察继承、派生和构造析构顺序，所以当前写法能够满足实验目标，虚函数和抽象类在实验 5.1 中专门实现和对比。

------

# 19. 一分钟速背版

> 实验 3 是交通工具继承与派生。我定义了 `Vehicle` 作为基类，保存所有交通工具共有的 `name` 和 `fuelTankCapacity`。`Car` 和 `Ship` public 继承 `Vehicle`，因为它们都是交通工具；`Truck` public 继承 `Car`，因为卡车是一种汽车，并额外增加 `loadLimit` 载重限制。
>
> `name` 和 `fuelTankCapacity` 使用 `protected`，派生类可以访问，类外不能直接访问。
>
> 创建 `Car` 时构造顺序是 `Vehicle -> Car`；创建 `Ship` 时是 `Vehicle -> Ship`；创建 `Truck` 时是 `Vehicle -> Car -> Truck`。析构顺序与构造相反。
>
> `Car` 和 `Truck` 按百公里油耗计算，`Ship` 按每海里油耗计算。
>
> 本实验的 `calcFuelConsumption` 不是虚函数，所以主要展示继承和函数隐藏，不是真正动态多态。虚函数和抽象类会在实验 5.1 中进一步对比。

------

# 20. 本实验最可能被问的 5 个问题

1. **为什么设计 `Vehicle` 基类？**
	因为汽车、轮船、卡车都是交通工具，具有名称和油箱容量等共同属性，放到基类中便于复用。
2. **为什么 `Truck` 继承 `Car`？**
	因为卡车是一种汽车，可以复用汽车的百公里油耗属性和计算逻辑，再扩展载重限制。
3. **为什么用 `protected`？**
	让派生类可以访问共同属性，但类外不能直接访问，兼顾复用和封装。
4. **`Truck` 的构造顺序是什么？**
	先构造 `Vehicle`，再构造 `Car`，最后构造 `Truck`。
5. **这题有没有动态多态？**
	没有真正运行时多态，因为 `calcFuelConsumption` 不是虚函数；这里只展示继承和函数隐藏，虚函数在实验 5.1 中讲。

------

# 21. 这份实验在最终课程体系中的位置

这份实验主要对应：

```text
05 继承、派生与多态性：
  基类、派生类、public 继承、protected、构造析构顺序、同名函数隐藏

03 类与对象：
  类的抽象、封装、构造函数、析构函数

04 程序结构：
  const 成员函数、对象生存期、作用域

07 命名空间：
  匿名命名空间封装 pauseForObservation
```

你可以在验收中这样衔接：

> 实验 2.2 重点是一个类内部如何管理动态资源；实验 3 开始关注类与类之间的关系，用继承把交通工具、汽车、轮船、卡车组织成类层次。下一步实验 5.1 会在这个交通工具体系上加入虚函数和抽象类，进一步体现运行时多态。