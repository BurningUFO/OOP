下面做 **第六份源码级验收准备：基础实验 5.1 `exp-5.1.cpp`——虚函数与抽象类**。

这份实验是继承、多态部分最核心的一题。它直接承接实验 3 的“交通工具”继承体系，专门比较三种情况：

```text
非虚函数
虚函数
纯虚函数 / 抽象类
```

题目要求是：针对实验 3 的交通工具类，把 `Vehicle` 中的 `calcFuelConsumption` 定义为虚函数，比较与非虚函数版本的差异；再把 `Vehicle` 定义为抽象类，也就是把 `calcFuelConsumption` 定义为纯虚函数，比较与非抽象类版本的差异。

你的 `exp-5.1.cpp` 非常适合验收，因为它不是只写一个最终版本，而是把 **非虚函数、虚函数、抽象类** 分成三个命名空间对比演示，并且源码注释已经明确写出：非虚函数是静态联编，虚函数是动态联编，抽象类包含纯虚函数不能直接实例化，`override` 用来检查重写签名，虚析构函数用于多态基类安全析构。

------

# 基础实验 5.1 源码级验收准备

## 1. 实验定位

文件：

```text
Basic Experiment/exp-5.1.cpp
```

实验主题：

```text
虚函数与抽象类
```

这份实验的核心目标是证明你理解：

```text
静态联编
动态联编
基类指针
虚函数 virtual
函数隐藏与函数重写的区别
override 的作用
纯虚函数 = 0
抽象类不能实例化
抽象类可以定义指针或引用
多态基类为什么通常需要虚析构函数
```

第 5 份教学文档明确说明，虚函数是动态绑定的基础，是非静态成员函数；在类声明中函数原型前写 `virtual`；基类中声明虚函数后，派生类中同原型函数自动成为虚函数；调用虚函数时，会根据对象所属的派生类决定调用哪个实现。

------

# 2. 题目要求与源码实现对照表

| 题目要求                              | 源码实现                                                     | 验收说明                                 |
| ------------------------------------- | ------------------------------------------------------------ | ---------------------------------------- |
| 比较非虚函数情况                      | `namespace NonVirtualDemo`                                   | 通过 `Vehicle*` 调用时绑定到基类版本     |
| 将 `calcFuelConsumption` 定义为虚函数 | `namespace VirtualDemo` 中 `virtual double calcFuelConsumption(...)` | 通过基类指针调用时动态绑定到派生类版本   |
| 派生类实现不同油耗计算                | `Car`、`Ship`、`Truck` 中的 `calcFuelConsumption`            | 汽车/卡车按百公里油耗，轮船按每海里油耗  |
| 测试基类指针调用差异                  | `Vehicle* vehicles[3] = {&car, &ship, &truck};`              | 同样的指针数组，对比非虚和虚函数结果     |
| 将基类定义为抽象类                    | `AbstractDemo::Vehicle` 中 `virtual ... = 0;`                | `Vehicle` 不能直接创建对象，只能作为接口 |
| 展示抽象类指针使用                    | `Vehicle* vehicles[3] = {...};`                              | 抽象类不能实例化，但能作为基类指针类型   |
| 使用 `override`                       | 派生类函数后加 `override`                                    | 编译器检查是否真的重写虚函数             |
| 使用虚析构函数                        | `virtual ~Vehicle() {}`                                      | 多态基类的安全写法                       |
| 主函数统一演示三部分                  | `showNonVirtualComparison()`、`showVirtualComparison()`、`showAbstractComparison()` | 结构清楚，便于验收对比                   |

------

# 3. 程序整体结构

你的程序分成四层：

```text
匿名命名空间
  pauseAtEnd()

NonVirtualDemo
  Vehicle
  Car
  Ship
  Truck

VirtualDemo
  Vehicle
  Car
  Ship
  Truck

AbstractDemo
  Vehicle
  Car
  Ship
  Truck

演示函数
  showNonVirtualComparison()
  showVirtualComparison()
  showAbstractComparison()

main()
  依次调用三个演示函数
```

验收时可以先整体概括：

> 这个实验我没有只写一个虚函数版本，而是把三种情况放在三个命名空间里对比。第一组 `NonVirtualDemo` 展示非虚函数通过基类指针调用时发生静态联编；第二组 `VirtualDemo` 把基类函数声明为 `virtual`，展示通过基类指针调用时发生动态联编；第三组 `AbstractDemo` 把基类函数改成纯虚函数，说明 `Vehicle` 成为抽象类，不能直接实例化，只能作为统一接口使用。

------

# 4. 为什么用三个命名空间

你的代码中同时出现了三套同名类：

```cpp
NonVirtualDemo::Vehicle
VirtualDemo::Vehicle
AbstractDemo::Vehicle
```

它们名字都叫 `Vehicle`、`Car`、`Ship`、`Truck`，但放在不同命名空间里，所以不会冲突。

这正好体现了第 7 章命名空间知识：每个命名空间都是一个作用域，不同命名空间可以有同名成员。命名空间能解决大型程序中的名字冲突问题。

### 老师可能问：为什么这里要用 `namespace NonVirtualDemo`、`VirtualDemo`、`AbstractDemo`？

答：

> 因为三组实验都需要定义 `Vehicle`、`Car`、`Ship`、`Truck` 这些同名类。如果都放在全局作用域，会发生重名冲突。放进不同命名空间后，它们属于不同作用域，可以并存，也方便对比三种实现方式。

------

# 5. 第一组：`NonVirtualDemo` 非虚函数

## 5.1 基类 `Vehicle` 的非虚函数

源码中第一组的 `Vehicle`：

```cpp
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
```

这里的关键是：

```cpp
double calcFuelConsumption(double distance) const
```

前面没有 `virtual`。

源码注释也明确说明：第一组故意让 `Vehicle::calcFuelConsumption` 不是 `virtual`，用来展示“基类指针调用时不会进入派生类版本”的问题；派生类中的同名函数只是隐藏基类同名函数，不构成运行时多态。

------

## 5.2 派生类有同名函数，但不是动态多态

第一组中 `Car` 和 `Ship` 都有自己的 `calcFuelConsumption`：

```cpp
double calcFuelConsumption(double distance_km) const {
    return fuelPer100Km * distance_km / 100.0;
}
double calcFuelConsumption(double distance_nm) const {
    return fuelPerNauticalMile * distance_nm;
}
```

但因为基类版本不是虚函数，所以通过基类指针调用时，不会根据实际对象类型调用派生类版本。

### 老师可能问：派生类里有同名函数，为什么通过基类指针还是调用基类版本？

答：

> 因为基类函数不是虚函数。非虚函数调用通常按指针的静态类型在编译期绑定。这里指针类型是 `Vehicle*`，所以 `vehicles[i]->calcFuelConsumption(...)` 会绑定到 `Vehicle::calcFuelConsumption`，即使它实际指向的是 `Car`、`Ship` 或 `Truck` 对象。

教学文档对静态联编和动态联编也做了区分：静态联编在编译阶段确定调用函数；动态联编在运行时确定具体调用哪个函数。

------

## 5.3 `showNonVirtualComparison` 的演示逻辑

源码：

```cpp
Vehicle* vehicles[3] = {&car, &ship, &truck};
double distances[3] = {120.0, 30.0, 120.0};

for (int i = 0; i < 3; ++i) {
    double fuel = vehicles[i]->calcFuelConsumption(distances[i]);
    cout << vehicles[i]->getName() << " 通过 Vehicle 指针调用结果: " << fuel << endl;
}
```

这里最关键的是：

```cpp
Vehicle* vehicles[3]
```

数组里存的是基类指针，但实际指向：

```text
Car 对象
Ship 对象
Truck 对象
```

在非虚函数情况下，调用结果都会走 `Vehicle` 基类版本，返回 `-1.0`，源码最后也输出结论：由于 `calcFuelConsumption` 不是虚函数，通过基类指针调用时只会绑定到 `Vehicle` 的版本。

### 老师可能问：第一组输出 `-1.0` 说明什么？

答：

> 说明通过 `Vehicle*` 调用非虚函数时，调用的是 `Vehicle` 的基类版本，而不是实际对象的 `Car`、`Ship`、`Truck` 版本。`-1.0` 是我在基类版本里故意返回的标志值，用来突出非虚函数没有动态绑定。

------

# 6. 第二组：`VirtualDemo` 虚函数

## 6.1 基类函数加 `virtual`

源码中第二组：

```cpp
class Vehicle {
protected:
    string name;

public:
    explicit Vehicle(const string& vehicle_name) : name(vehicle_name) {}
    virtual ~Vehicle() {}

    virtual double calcFuelConsumption(double distance) const {
        cout << "[虚函数] Vehicle 基类默认实现被调用，"
             << name << " 的距离参数为 " << distance << "。" << endl;
        return -1.0;
    }

    string getName() const {
        return name;
    }
};
```

核心变化是：

```cpp
virtual double calcFuelConsumption(double distance) const
```

加上 `virtual` 后，通过基类指针或引用调用这个函数时，会在运行时根据实际对象类型选择函数版本。

第 5 份教学文档明确说，虚函数是动态绑定的基础，调用对象虚函数时，根据对象所属的派生类决定调用哪个函数实现。

------

## 6.2 派生类用 `override` 重写虚函数

源码中派生类函数写成：

```cpp
double calcFuelConsumption(double distance_km) const override {
    return fuelPer100Km * distance_km / 100.0;
}
double calcFuelConsumption(double distance_nm) const override {
    return fuelPerNauticalMile * distance_nm;
}
```

`override` 的作用是告诉编译器：

```text
我这里是要重写基类虚函数
```

如果函数名、参数列表、`const` 等签名不一致，编译器会报错。

源码注释也明确说明：`override` 表示重写基类虚函数；如果参数或 `const` 写错，编译器会报错。

### 老师可能问：`override` 有什么用？

答：

> `override` 是一种检查机制。它告诉编译器这个函数必须重写基类虚函数。如果我不小心把参数类型、函数名或末尾的 `const` 写错，编译器会报错，避免本来想重写，结果变成了函数隐藏或重载。

------

## 6.3 `Truck` 为什么调用 `Car::calcFuelConsumption`

源码：

```cpp
class Truck : public Car {
public:
    Truck(const string& truck_name, double fuel_consumption)
        : Car(truck_name, fuel_consumption) {}

    double calcFuelConsumption(double distance_km) const override {
        return Car::calcFuelConsumption(distance_km);
    }
};
```

这里 `Truck` 重写了虚函数，但实现上复用了 `Car` 的百公里油耗公式。

### 老师可能问：为什么 `Truck` 的函数里写 `Car::calcFuelConsumption(distance_km)`？

答：

> 因为本实验中卡车和汽车的油耗计算公式相同，都是百公里油耗乘以公里数再除以 100。`Truck` 是一种 `Car`，所以可以复用 `Car` 的实现。这里仍然写一个 `override`，是为了说明 `Truck` 也可以作为具体派生类参与多态调用。

------

## 6.4 `showVirtualComparison` 的演示逻辑

第二组使用同样的结构：

```cpp
Vehicle* vehicles[3] = {&car, &ship, &truck};
double distances[3] = {120.0, 30.0, 120.0};

for (int i = 0; i < 3; ++i) {
    double fuel = vehicles[i]->calcFuelConsumption(distances[i]);
    cout << vehicles[i]->getName() << " 通过 Vehicle 指针调用结果: " << fuel << endl;
}
```

区别是：这次 `calcFuelConsumption` 是虚函数，所以会动态绑定到实际对象类型。

源码注释和输出结论也说明：同样通过 `Vehicle*` 调用，但 `calcFuelConsumption` 是 `virtual`，所以运行时会根据实际对象类型分派到 `Car`、`Ship`、`Truck`。

预期结果：

```text
Car: 8.2 * 120 / 100 = 9.84
Ship: 18.5 * 30 = 555.00
Truck: 26.0 * 120 / 100 = 31.20
```

### 老师可能问：为什么第二组能调用派生类版本？

答：

> 因为基类 `Vehicle` 中的 `calcFuelConsumption` 被声明为 `virtual`，派生类又用相同签名重写了它。通过 `Vehicle*` 调用虚函数时，程序运行时会根据指针实际指向的对象类型进行动态绑定，所以会调用 `Car`、`Ship` 或 `Truck` 的版本。

------

# 7. 第三组：`AbstractDemo` 纯虚函数与抽象类

## 7.1 基类 `Vehicle` 是抽象类

源码：

```cpp
class Vehicle {
protected:
    string name;

public:
    explicit Vehicle(const string& vehicle_name) : name(vehicle_name) {}
    virtual ~Vehicle() {}

    virtual double calcFuelConsumption(double distance) const = 0;

    string getName() const {
        return name;
    }
};
```

核心是：

```cpp
virtual double calcFuelConsumption(double distance) const = 0;
```

`= 0` 表示纯虚函数。只要类中存在纯虚函数，这个类就是抽象类。

教学文档也明确说明，带有纯虚函数的类称为抽象类，纯虚函数只定义方法调用格式。

### 老师可能问：什么是纯虚函数？

答：

> 纯虚函数是在虚函数声明后加 `= 0`，表示基类只规定接口，不提供具体实现。它要求具体派生类必须实现该函数。

### 老师可能问：什么是抽象类？

答：

> 含有纯虚函数的类就是抽象类。抽象类不能直接创建对象，只能作为基类使用，用来定义统一接口。

------

## 7.2 抽象类不能实例化，但可以定义指针或引用

源码演示中输出说明：

```cpp
cout << "说明：此时 Vehicle 是抽象类，不能直接创建 Vehicle 对象，只能创建派生类对象。" << endl;
```

然后仍然可以写：

```cpp
Vehicle* vehicles[3] = {&car, &ship, &truck};
```

源码注释也写明：抽象类不能写 `Vehicle v;`，但可以定义 `Vehicle*` 或 `Vehicle&` 指向具体派生类对象。

### 老师可能问：抽象类不能创建对象，那为什么还能写 `Vehicle* vehicles[3]`？

答：

> 抽象类不能实例化，也就是不能创建 `Vehicle v;` 这种具体对象。但指针或引用本身不是抽象类对象，它们可以指向具体派生类对象。这样就能用抽象基类作为统一接口，通过虚函数调用具体派生类实现。

------

## 7.3 抽象类的设计意义

第三组和第二组相比，核心区别是：

```text
第二组：Vehicle 有默认实现，返回 -1.0
第三组：Vehicle 没有默认实现，强制派生类实现
```

如果 `Vehicle` 本身没有合理的油耗计算公式，那么把它设计成抽象类更合理。因为“交通工具”只是一个抽象概念，真正知道油耗公式的是汽车、轮船、卡车这些具体交通工具。

源码最后也输出结论：纯虚函数不仅保留动态绑定，还强制所有具体派生类必须实现该接口。

### 老师可能问：为什么把 `Vehicle` 设计成抽象类更合理？

答：

> 因为“交通工具”这个概念太抽象，本身没有统一的油耗公式。汽车按百公里油耗算，轮船按每海里油耗算。把 `calcFuelConsumption` 设计为纯虚函数，可以规定所有具体交通工具都必须提供自己的油耗计算方式，同时禁止直接创建没有具体意义的 `Vehicle` 对象。

------

# 8. 虚析构函数

你的 `VirtualDemo::Vehicle` 和 `AbstractDemo::Vehicle` 都写了：

```cpp
virtual ~Vehicle() {}
```

源码注释说，多态基类建议使用 virtual 析构函数，保证将来通过 `Vehicle* delete` 时析构完整。

第 5 份教学文档也明确说明：当可能通过基类指针删除派生类对象时，需要虚析构函数；如果允许别人通过基类指针调用对象析构函数，并且被析构对象是有重要析构函数的派生类对象，就需要让基类析构函数成为虚函数。

### 老师可能问：为什么多态基类析构函数要写 `virtual`？

答：

> 因为如果将来有 `Vehicle* p = new Car(...); delete p;`，基类析构函数不是虚函数时，可能只调用基类析构，派生类部分析构不完整。如果基类析构函数是 `virtual`，通过基类指针删除派生类对象时，会正确调用派生类析构函数，再调用基类析构函数。

### 老师可能追问：本实验有没有通过基类指针 `delete` 派生对象？

答：

> 没有。本实验中基类指针指向的是局部对象地址，例如 `&car`、`&ship`、`&truck`，不需要 `delete`。但因为这个类是多态基类，写虚析构函数是良好习惯，也为以后使用动态对象做好准备。

------

# 9. 多态成立条件

本实验最重要的一句话：

```text
多态成立条件：
基类中有虚函数
派生类重写虚函数
通过基类指针或引用调用该虚函数
```

源码注释也明确写出：多态成立条件是“基类虚函数 + 派生类重写 + 通过基类指针或引用调用”。

### 老师可能问：多态成立需要什么条件？

答：

> 第一，基类函数必须声明为 `virtual`；第二，派生类要用相同签名重写这个虚函数；第三，要通过基类指针或引用调用这个虚函数。这样程序运行时才能根据实际对象类型调用对应派生类版本。

------

# 10. 静态联编与动态联编对照表

| 对比项               | 非虚函数            | 虚函数                         |
| -------------------- | ------------------- | ------------------------------ |
| 绑定时间             | 编译期              | 运行期                         |
| 依据                 | 指针/引用的静态类型 | 实际对象类型                   |
| 本实验对应           | `NonVirtualDemo`    | `VirtualDemo` / `AbstractDemo` |
| 通过 `Vehicle*` 调用 | 调用 `Vehicle` 版本 | 调用 `Car/Ship/Truck` 版本     |
| 结果                 | 都返回 `-1.0`       | 返回具体油耗                   |
| 术语                 | 静态联编            | 动态联编                       |

教学文档第 67 页也用 `Phone* my_phone` 指向 `MobilePhone` 的例子说明：如果 `fee()` 不是虚函数，则静态绑定到 `Phone::fee()`；如果是虚函数，则运行时根据目标对象类型调用相应版本。

------

# 11. 函数隐藏、重载、重写的区别

这题很容易被老师追问“隐藏、重载、重写有什么区别”。

## 11.1 函数隐藏

本实验第一组 `NonVirtualDemo` 中：

```cpp
Vehicle::calcFuelConsumption
Car::calcFuelConsumption
Ship::calcFuelConsumption
```

基类函数不是虚函数，派生类定义同名函数。这是 **隐藏**，不是运行时多态意义的重写。

答：

> 非虚函数情况下，派生类同名函数会隐藏基类同名函数。通过派生类对象调用会优先调用派生类版本；通过基类指针调用则仍按基类类型调用基类版本。

## 11.2 函数重载

函数重载是同一作用域内，函数名相同但参数列表不同。

本实验主要不是演示重载。

## 11.3 虚函数重写

第二、三组中，基类声明虚函数：

```cpp
virtual double calcFuelConsumption(double distance) const
```

派生类用相同签名：

```cpp
double calcFuelConsumption(double distance_km) const override
```

这是重写。

答：

> 重写要求基类函数是虚函数，派生类函数签名与基类虚函数一致。通过基类指针或引用调用时，才会产生动态绑定。

------

# 12. 三组演示的预期输出含义

## 12.1 第一组：非虚函数

输出重点：

```text
[非虚函数] 通过 Vehicle 指针调用了基类版本
结果: -1.00
```

含义：

```text
实际对象虽然是 Car / Ship / Truck
但指针类型是 Vehicle*
非虚函数按静态类型绑定到 Vehicle 版本
```

## 12.2 第二组：虚函数

输出重点：

```text
家用汽车 通过 Vehicle 指针调用结果: 9.84
近海轮船 通过 Vehicle 指针调用结果: 555.00
重型卡车 通过 Vehicle 指针调用结果: 31.20
```

含义：

```text
基类指针调用虚函数
运行时根据实际对象类型分派
```

## 12.3 第三组：抽象类

输出重点：

```text
Vehicle 是抽象类，不能直接创建 Vehicle 对象
通过抽象基类指针调用结果: ...
```

含义：

```text
抽象类不能实例化
但能通过基类指针统一管理具体派生类对象
```

------

# 13. 知识点映射表

| 课程章节      | 知识点                 | 源码体现                                            | 验收讲法                         |
| ------------- | ---------------------- | --------------------------------------------------- | -------------------------------- |
| 05 继承与派生 | 基类与派生类           | `Vehicle`、`Car`、`Ship`、`Truck`                   | 交通工具类层次                   |
| 05 类型兼容   | 基类指针指向派生类对象 | `Vehicle* vehicles[3] = {&car, &ship, &truck};`     | public 派生类对象可当作基类对象  |
| 05 静态联编   | 非虚函数绑定           | `NonVirtualDemo`                                    | 通过 `Vehicle*` 调用基类版本     |
| 05 动态联编   | 虚函数绑定             | `VirtualDemo`                                       | 运行时根据实际对象调用派生类版本 |
| 05 虚函数     | `virtual`              | `virtual double calcFuelConsumption(...)`           | 动态多态基础                     |
| 05 函数重写   | `override`             | 派生类 `calcFuelConsumption(...) const override`    | 检查重写签名                     |
| 05 抽象类     | 纯虚函数               | `virtual ... = 0;`                                  | `Vehicle` 只能作为接口           |
| 05 虚析构函数 | `virtual ~Vehicle()`   | `VirtualDemo` 和 `AbstractDemo`                     | 多态基类安全析构                 |
| 07 命名空间   | 多命名空间隔离同名类   | `NonVirtualDemo`、`VirtualDemo`、`AbstractDemo`     | 避免三组同名类冲突               |
| 04 const      | 常成员函数             | `calcFuelConsumption(...) const`、`getName() const` | 只读函数不修改对象               |

------

# 14. 现场演示建议

## 14.1 编译方式

Windows MinGW：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic exp-5.1.cpp -o exp-5.1.exe
```

运行：

```bash
.\exp-5.1.exe
```

当前源码使用了：

```cpp
#include <windows.h>
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
system("pause");
```

所以更适合 Windows 控制台环境。

另外，源码中 `pauseAtEnd()` 使用了 `getenv` 和 `system`，标准写法应包含：

```cpp
#include <cstdlib>
```

当前代码片段中未显式包含 `<cstdlib>`，有些编译器可能通过其他头间接通过，但更规范的做法是补上 `<cstdlib>`。这属于小型可移植性/规范性风险，不影响你讲解虚函数核心逻辑。

------

## 14.2 快速演示方式

如果不想最后暂停，可以设置：

CMD：

```bash
set NO_PAUSE=1
exp-5.1.exe
```

PowerShell：

```powershell
$env:NO_PAUSE=1
.\exp-5.1.exe
```

------

## 14.3 现场重点看哪几行输出

你现场运行时不需要讲所有输出，只要抓住三组结论。

第一组：

```text
非虚函数
通过 Vehicle 指针调用了基类版本
结果 -1.00
```

第二组：

```text
虚函数
家用汽车结果 9.84
近海轮船结果 555.00
重型卡车结果 31.20
```

第三组：

```text
纯虚函数 / 抽象类
Vehicle 是抽象类，不能直接创建 Vehicle 对象
通过抽象基类指针调用具体派生类结果
```

------

# 15. 现场讲解稿

你可以按下面这段直接讲：

> 这个实验是对实验 3 交通工具类的进一步改造，主要比较非虚函数、虚函数和纯虚函数。
>
> 我把三种实现分别放在三个命名空间中：`NonVirtualDemo`、`VirtualDemo` 和 `AbstractDemo`。这样三组里都可以定义 `Vehicle`、`Car`、`Ship`、`Truck`，但不会产生名字冲突。
>
> 第一组中 `calcFuelConsumption` 不是虚函数。虽然 `Vehicle* vehicles[3]` 实际分别指向 `Car`、`Ship`、`Truck`，但是通过 `Vehicle*` 调用非虚函数时，会根据指针的静态类型绑定到 `Vehicle` 版本，所以结果都是基类版本的 `-1.0`。
>
> 第二组中我把 `Vehicle::calcFuelConsumption` 改成 `virtual`，派生类用 `override` 重写。此时同样通过 `Vehicle*` 调用函数，程序会在运行时根据实际对象类型动态绑定到 `Car`、`Ship` 或 `Truck` 的版本。
>
> 第三组中我把 `Vehicle::calcFuelConsumption` 改成纯虚函数 `= 0`，这样 `Vehicle` 就成为抽象类。抽象类不能直接创建对象，但可以定义基类指针或引用指向具体派生类对象。这样既保留了动态多态，又强制每个具体交通工具实现自己的油耗计算。
>
> 另外，在虚函数和抽象类版本中，基类析构函数写成 `virtual ~Vehicle()`，这是多态基类的安全写法。如果以后通过基类指针 `delete` 派生类对象，可以保证析构完整。

------

# 16. 老师高频追问与标准回答

## 问题 1：这道题主要考察什么？

答：

> 主要考察虚函数、动态联编、抽象类和纯虚函数。它通过三组代码对比说明：非虚函数通过基类指针调用时绑定到基类版本；虚函数通过基类指针调用时会动态绑定到实际派生类版本；纯虚函数会让基类成为抽象类，不能直接实例化，只能作为统一接口。

------

## 问题 2：非虚函数和虚函数通过基类指针调用有什么区别？

答：

> 非虚函数按指针的静态类型绑定。这里指针是 `Vehicle*`，所以调用 `Vehicle` 版本。虚函数按实际对象类型动态绑定，`Vehicle*` 实际指向 `Car` 就调用 `Car` 版本，指向 `Ship` 就调用 `Ship` 版本。

------

## 问题 3：什么是静态联编？

答：

> 静态联编是在编译阶段确定函数调用关系。非虚函数通过基类指针调用时，通常根据指针的静态类型决定调用哪个函数。

------

## 问题 4：什么是动态联编？

答：

> 动态联编是在运行时确定具体调用哪个函数。虚函数通过基类指针或引用调用时，会根据实际对象类型选择派生类实现。

------

## 问题 5：多态成立需要哪些条件？

答：

> 需要三个条件：基类函数声明为 `virtual`；派生类重写该虚函数；通过基类指针或引用调用该虚函数。

------

## 问题 6：为什么第一组 `Car` 明明有自己的函数，却没有调用？

答：

> 因为第一组的基类函数不是虚函数。`Vehicle* vehicles[3]` 的静态类型是 `Vehicle*`，所以 `vehicles[i]->calcFuelConsumption()` 被绑定到 `Vehicle` 的版本。派生类同名函数只是隐藏基类函数，不构成运行时多态。

------

## 问题 7：`virtual` 写在哪里？

答：

> `virtual` 写在基类函数声明前面，例如 `virtual double calcFuelConsumption(double distance) const`。文档也强调 `virtual` 用于类声明中的函数原型。

------

## 问题 8：派生类里还要不要写 `virtual`？

答：

> 基类函数声明为虚函数后，派生类中同原型函数自动也是虚函数。可以不写 `virtual`，但我写了 `override`，这样更明确，也能让编译器检查是否真正重写。

------

## 问题 9：`override` 有什么作用？

答：

> `override` 表示这个函数必须重写基类虚函数。如果函数签名写错，比如参数类型或 `const` 不一致，编译器会报错，避免误写成函数隐藏或重载。

------

## 问题 10：什么是纯虚函数？

答：

> 纯虚函数是在虚函数声明后加 `= 0`，例如 `virtual double calcFuelConsumption(double distance) const = 0;`。它只规定接口，不提供普通实现，要求派生类必须实现。

------

## 问题 11：什么是抽象类？

答：

> 含有纯虚函数的类是抽象类。抽象类不能直接创建对象，只能作为基类使用，用来定义统一接口。

------

## 问题 12：为什么 `Vehicle` 适合设计成抽象类？

答：

> 因为“交通工具”本身没有统一油耗公式，汽车、轮船、卡车的计算方式不同。让 `Vehicle` 只规定 `calcFuelConsumption` 接口，具体公式交给派生类实现，更符合抽象类设计。

------

## 问题 13：抽象类不能实例化，为什么还能定义 `Vehicle*`？

答：

> 抽象类不能创建具体对象，但可以定义指针或引用。`Vehicle*` 可以指向具体派生类对象，这样就能用统一接口调用不同派生类实现。

------

## 问题 14：虚函数和纯虚函数有什么区别？

答：

> 虚函数可以有基类默认实现，派生类可以选择重写；纯虚函数没有普通默认实现，基类只规定接口，派生类必须实现，否则派生类也会成为抽象类。

------

## 问题 15：为什么基类析构函数要写 `virtual`？

答：

> 如果将来通过基类指针删除派生类对象，例如 `Vehicle* p = new Car(...); delete p;`，基类析构函数不是虚函数可能导致派生类析构不完整。写成 `virtual ~Vehicle()` 可以保证正确析构整个对象。

------

## 问题 16：本实验有没有通过基类指针 delete 派生对象？

答：

> 没有。这里的 `Vehicle*` 指向的是局部对象地址，不需要 `delete`。但由于 `Vehicle` 是多态基类，写虚析构函数是良好设计习惯，也方便后续扩展到动态对象。

------

## 问题 17：`Vehicle* vehicles[3] = {&car, &ship, &truck};` 为什么合法？

答：

> 因为 `Car`、`Ship`、`Truck` 都是 `Vehicle` 的 public 派生类，派生类对象可以当作基类对象使用，所以基类指针可以指向派生类对象。

------

## 问题 18：通过基类指针能不能调用派生类特有函数？

答：

> 不能直接调用。通过 `Vehicle*` 只能看到 `Vehicle` 接口中声明的成员。要调用派生类特有函数，需要使用派生类对象、派生类指针，或者进行合理的类型转换。

------

## 问题 19：函数隐藏、重载、重写有什么区别？

答：

> 重载是在同一作用域中函数名相同但参数列表不同；隐藏是派生类定义同名函数后隐藏基类同名函数；重写是基类函数为虚函数，派生类用相同签名提供新的实现，并通过基类指针或引用实现动态绑定。

------

## 问题 20：这个实验和实验 3 有什么关系？

答：

> 实验 3 主要展示交通工具继承结构、`protected`、构造析构顺序和非虚同名函数。实验 5.1 在这个基础上进一步引入虚函数和抽象类，重点说明通过基类指针调用时，非虚函数和虚函数的行为差异。

------

# 17. 验收风险点与修正建议

| 风险点                                              | 当前源码情况                                              | 验收时怎么说                                                 | 是否必须改                     |
| --------------------------------------------------- | --------------------------------------------------------- | ------------------------------------------------------------ | ------------------------------ |
| Windows 依赖                                        | 使用 `windows.h`、`SetConsoleOutputCP`、`system("pause")` | 为 Windows 控制台中文显示和暂停服务                          | Windows 验收不必改；跨平台需改 |
| 缺少 `<cstdlib>`                                    | 使用 `getenv/system`，但片段中未显式包含 `<cstdlib>`      | 某些环境可能间接可用，但标准写法应补上                       | 建议补                         |
| 第一组 `Truck` 没有自己的非虚 `calcFuelConsumption` | `Truck` 继承 `Car` 的计算逻辑                             | 本实验第一组重点是基类指针调用非虚函数，而不是 Truck 自身公式 | 可接受                         |
| 没有动态 `new` 派生类对象                           | 使用局部对象地址放入 `Vehicle*` 数组                      | 已能展示动态绑定；虚析构是为未来通过基类指针 delete 做准备   | 不必改                         |
| `Vehicle` 默认虚函数返回 `-1.0`                     | 第二组基类有默认实现                                      | 用作默认标志；第三组用纯虚函数表达更严格接口                 | 可接受                         |
| 没有展示 `Vehicle v;` 编译错误                      | 通过输出说明抽象类不能实例化                              | 验收时口头说明即可，不建议保留无法编译代码                   | 不必改                         |

------

# 18. 可选优化说明

如果老师问“还能怎么改进”，可以说：

> 可以补上 `<cstdlib>`，使 `getenv` 和 `system` 的声明更规范。还可以增加一个注释掉的示例 `// AbstractDemo::Vehicle v("交通工具");`，说明这行如果取消注释会编译失败，因为抽象类不能实例化。若要进一步贴近真实项目，可以用 `vector<Vehicle*>` 或 `vector<unique_ptr<Vehicle>>` 管理多个交通工具对象，不过这涉及容器和智能指针，当前实验重点是虚函数和抽象类。

------

# 19. 一分钟速背版

> 实验 5.1 是虚函数和抽象类实验。我把交通工具体系分成三组命名空间对比：非虚函数、虚函数和纯虚函数。
>
> 第一组 `NonVirtualDemo` 中，`calcFuelConsumption` 不是虚函数。虽然 `Vehicle*` 实际指向 `Car`、`Ship`、`Truck`，但通过基类指针调用时按静态类型绑定到 `Vehicle` 版本，所以结果是基类返回的 `-1.0`。
>
> 第二组 `VirtualDemo` 中，我把 `calcFuelConsumption` 声明为 `virtual`，派生类用 `override` 重写。此时同样通过 `Vehicle*` 调用，运行时会根据实际对象类型动态绑定到对应派生类版本。
>
> 第三组 `AbstractDemo` 中，我把 `calcFuelConsumption` 声明为纯虚函数 `= 0`，`Vehicle` 成为抽象类，不能直接创建对象，只能作为统一接口，通过基类指针指向具体派生类对象。
>
> 多态成立条件是：基类虚函数、派生类重写、通过基类指针或引用调用。虚函数和抽象类版本中基类析构函数写成 `virtual`，是为了保证将来通过基类指针删除派生对象时析构完整。

------

# 20. 本实验最可能被问的 5 个问题

1. **非虚函数和虚函数通过基类指针调用有什么区别？**
	非虚函数按基类指针的静态类型绑定到基类版本；虚函数按实际对象类型动态绑定到派生类版本。
2. **多态成立需要什么条件？**
	基类函数为 `virtual`，派生类重写该函数，通过基类指针或引用调用。
3. **什么是抽象类？**
	含有纯虚函数的类是抽象类，不能直接实例化，只能作为基类定义统一接口。
4. **`override` 有什么作用？**
	告诉编译器这个函数必须重写基类虚函数，签名不一致会报错。
5. **为什么多态基类析构函数要 virtual？**
	为了通过基类指针删除派生类对象时能完整调用派生类和基类析构函数。

------

# 21. 这份实验在最终课程体系中的位置

这份实验主要对应：

```text
05 继承、派生与多态性：
  虚函数、动态联编、抽象类、纯虚函数、虚析构函数、基类指针

04 C++ 程序设计与结构：
  const 成员函数、对象生存期

07 命名空间：
  用不同 namespace 隔离三组同名类

06 指针：
  基类指针数组 Vehicle* vehicles[3]
```

你可以在验收中这样衔接：

> 实验 3 已经建立了 `Vehicle -> Car/Ship -> Truck` 的继承结构，但它还没有真正体现动态多态。实验 5.1 专门用同样的基类指针调用方式，对比非虚函数、虚函数和纯虚函数，从而说明 C++ 中运行时多态是如何通过虚函数实现的。