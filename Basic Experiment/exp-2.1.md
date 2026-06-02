下面做 **第二份源码级验收准备：基础实验 2.1 `exp-2.1.cpp`——Point 与 Triangle 类**。

这份实验开始真正进入 **类与对象、封装、组合、构造函数、析构函数、对象生命周期、`const` 成员函数**。题目要求你定义 `Point` 类和 `Triangle` 类：`Point` 表示二维点，默认坐标为 `(1,1)`；`Triangle` 由三个 `Point` 顶点组成，能够计算周长、面积，判断两个三角形是否全等，并观察 `Point` 和 `Triangle` 构造函数、析构函数的调用顺序。

你的 `exp-2.1.cpp` 已经把这几个验收点写得比较完整：`Point` 抽象二维点，`Triangle` 组合三个 `Point` 对象，坐标和顶点都设为 `private`，并且用构造/析构输出对象地址来观察生命周期。源码注释也明确写到：`Triangle` 和 `Point` 是组合关系，不是继承关系；创建 `Triangle` 时先构造三个 `Point` 成员，析构顺序相反。

------

# 基础实验 2.1 源码级验收准备

## 1. 实验定位

文件：

```text
Basic Experiment/exp-2.1.cpp
```

实验主题：

```text
Point 与 Triangle 类
```

核心目标不是只会算三角形面积，而是证明你掌握：

```text
类与对象
抽象与封装
private 数据成员
public 成员函数
类的组合 has-a
构造函数与析构函数
对象生命周期
const 成员函数
const 引用参数
浮点数比较
```

这份实验是你从“函数式基础实验”过渡到“面向对象实验”的第一题。第 3 份教学文档强调，面向对象程序设计要把问题转化为对象，找出对象的属性和操作方法；抽象包括数据抽象和行为抽象，封装则是把属性和行为结合成类。

------

# 2. 题目要求与源码实现对照表

| 题目要求                                      | 源码实现                                           | 验收说明                              |
| --------------------------------------------- | -------------------------------------------------- | ------------------------------------- |
| 定义 `Point` 类，属性为点坐标 `(x, y)`        | `class Point { private: double x; double y; ... }` | 用 `private` 封装坐标，外部不能直接改 |
| 用户不输入坐标时，默认初始化为 `(1,1)`        | `Point(double x_val = 1.0, double y_val = 1.0)`    | 默认参数 + 初始化列表                 |
| 提供计算两点距离的成员函数                    | `double distanceTo(const Point& p) const`          | 只读函数，加 `const`                  |
| 定义 `Triangle` 类，属性包括三个 `Point` 顶点 | `Point p1; Point p2; Point p3;`                    | 这是类的组合关系                      |
| 计算三角形周长                                | `getPerimeter()`                                   | 调用 `getSides()` 求三边后相加        |
| 计算三角形面积                                | `getArea()`                                        | 使用海伦公式                          |
| 创建两个 `Triangle` 对象                      | `Triangle t1(1); Triangle t2(2);`                  | 在局部代码块中创建，便于观察析构      |
| 输入三角形三个顶点                            | `inputVertices()`                                  | 每个顶点调用 `Point::input()`         |
| 判断两个三角形是否全等                        | `areCongruent(t1, t2)`                             | 获取三边，排序后比较                  |
| 观察构造和析构调用                            | 构造/析构函数中输出对象地址并暂停                  | 能解释构造析构顺序                    |

------

# 3. 程序整体结构

你的程序可以按这个结构讲：

```text
Point 类
  - private: x, y
  - 构造函数 / 拷贝构造 / 析构函数
  - input()
  - distanceTo()

Triangle 类
  - private: p1, p2, p3, id
  - 构造函数 / 析构函数
  - inputVertices()
  - getSides()
  - getPerimeter()
  - getArea()

全局函数
  - areCongruent()

main()
  - 创建两个 Triangle 对象
  - 输入顶点
  - 输出周长和面积
  - 判断是否全等
  - 离开作用域观察析构顺序
```

验收时可以概括为：

> 这道题我把“点”抽象成 `Point` 类，把“三角形”抽象成 `Triangle` 类。`Triangle` 不是继承 `Point`，而是包含三个 `Point` 对象，所以它们之间是组合关系，也就是 has-a。程序通过成员函数完成输入、距离计算、周长面积计算和全等判断。

------

# 4. 核心代码讲解

## 4.1 匿名命名空间与暂停函数

源码中有：

```cpp
namespace {
void pauseForObservation() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}
}
```

这个函数用于构造/析构时暂停，方便你观察对象创建和销毁顺序。它放在匿名命名空间里，表示这个辅助函数只在当前源文件内部使用，避免暴露成全局接口。

验收时老师如果问：

**为什么这里写了 `namespace { ... }`？**

可以答：

> 这是匿名命名空间，里面的函数只在当前 `.cpp` 文件中可见。`pauseForObservation()` 只是本实验内部观察构造析构顺序的辅助函数，不需要给其他文件使用，所以放在匿名命名空间中可以避免名字污染。

这个点能顺带对应第 7 章命名空间知识。

------

## 4.2 `Point` 类：点的抽象与封装

源码核心结构：

```cpp
class Point {
private:
    double x;
    double y;

public:nba
    Point(double x_val = 1.0, double y_val = 1.0)
        : x(x_val), y(y_val) {}

    void input(const string& point_name);
    double distanceTo(const Point& p) const;
};
```

这里 `Point` 类把二维点抽象成两个坐标：

```text
属性：x, y
行为：输入坐标、计算到另一个点的距离
```

`x` 和 `y` 是 `private`，外部不能直接写：

```cpp
point.x = 10; // 不允许
```

外部只能通过成员函数操作点对象，例如：

```cpp
p1.input("顶点 A");
p1.distanceTo(p2);
```

这体现了封装。教学文档中也说，类把属性表示为数据成员，把行为表示为成员函数，封装的目的之一是增强安全性，让使用者通过外部接口访问类成员。

### 老师可能问：为什么 `x`、`y` 要设为 `private`？

答：

> 因为坐标是点对象的内部状态，设为 `private` 可以防止外部随意修改。外部需要输入或使用坐标时，通过 `input()` 和 `distanceTo()` 这些成员函数完成。这样体现了数据隐藏和封装。

------

## 4.3 `Point` 构造函数：默认参数与初始化列表

源码：

```cpp
Point(double x_val = 1.0, double y_val = 1.0) : x(x_val), y(y_val) {
    cout << "  -> [构造 Point] 对象地址: " << this
         << "，坐标: (" << x << ", " << y << ")" << endl;
    pauseForObservation();
}
```

这里有三个验收点：

第一，默认参数：

```cpp
double x_val = 1.0, double y_val = 1.0
```

表示如果用户不传坐标，就默认构造为 `(1,1)`，符合题目要求。

第二，初始化列表：

```cpp
: x(x_val), y(y_val)
```

表示对象创建时直接初始化成员变量，而不是进入函数体后再赋值。

第三，`this` 指针：

```cpp
this
```

输出当前对象地址，帮助观察哪个对象正在被构造。

### 老师可能问：为什么用初始化列表？

答：

> 初始化列表是在对象成员创建时直接初始化成员变量，比在构造函数体内赋值更直接。这里 `x` 和 `y` 在对象创建时就得到初值，保证 `Point` 对象一创建就是有效状态。

### 老师可能问：`this` 是什么？

答：

> `this` 是成员函数中的隐含指针，指向当前调用该成员函数的对象。这里输出 `this` 是为了观察每个 `Point` 对象的地址，帮助判断构造和析构对应的是哪个对象。

------

## 4.4 `Point` 拷贝构造函数

源码：

```cpp
Point(const Point& other) : x(other.x), y(other.y) {
    cout << "  -> [拷贝构造 Point] 新对象地址: " << this
         << "，来源对象地址: " << &other
         << "，坐标: (" << x << ", " << y << ")" << endl;
    pauseForObservation();
}
```

这个拷贝构造函数主要用于观察对象复制。当前程序核心逻辑中，大部分地方使用引用参数，例如：

```cpp
double distanceTo(const Point& p) const;
bool areCongruent(const Triangle& t1, const Triangle& t2);
```

所以正常情况下不会频繁复制对象。源码注释也说明，按引用传递可以减少拷贝。

### 老师可能问：为什么拷贝构造函数参数要用引用？

答：

> 如果拷贝构造函数参数按值传递，就需要先复制实参来初始化形参，而复制又要调用拷贝构造函数，会造成递归调用。用引用可以避免这个问题。

### 老师可能问：这里为什么是 `const Point& other`？

答：

> `const` 表示拷贝过程中不会修改来源对象；引用避免复制，提高效率。这个写法也能接收常量对象和临时对象。

------

## 4.5 `Point` 析构函数

源码：

```cpp
~Point() {
    cout << "  -> [析构 Point] 对象地址: " << this
         << "，坐标: (" << x << ", " << y << ")" << endl;
    pauseForObservation();
}
```

`Point` 没有动态内存，所以析构函数不需要释放资源。这里写析构函数主要是为了满足题目要求：观察析构调用顺序。

### 老师可能问：`Point` 没有 `new`，为什么还写析构函数？

答：

> 从资源管理角度看，`Point` 不一定需要自定义析构函数，因为它没有动态资源。但题目要求观察构造和析构函数调用情况，所以我在析构函数中输出对象地址和坐标，用来观察对象生命周期。

------

## 4.6 `Point::input`：输入坐标并处理非法输入

源码：

```cpp
void input(const string& point_name) {
    while (true) {
        cout << "请输入" << point_name << "的坐标 x y: ";
        if (cin >> x >> y) {
            break;
        }

        cout << "输入无效，请输入两个数字。" << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}
```

这个函数体现了：

```text
成员函数可以修改 private 成员
while 循环输入校验
cin 状态检查
输入失败后 clear + ignore
```

### 老师可能问：为什么这里能直接修改 `x` 和 `y`？

答：

> 因为 `input()` 是 `Point` 类的成员函数，成员函数可以直接访问本类的 `private` 成员。类外不能直接访问 `x` 和 `y`，但类内成员函数可以。

### 老师可能问：`cin.clear()` 和 `cin.ignore()` 是干什么的？

答：

> 如果用户输入了非数字，`cin` 会进入失败状态，后续输入无法正常读取。`cin.clear()` 用来清除错误状态，`cin.ignore()` 用来丢弃当前输入行中剩余的非法内容，然后重新输入。

------

## 4.7 `Point::distanceTo`：两点距离

源码：

```cpp
double distanceTo(const Point& p) const {
    return sqrt((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y));
}
```

这个函数体现了两个重要点。

第一，参数是：

```cpp
const Point& p
```

避免拷贝另一个点对象，并保证不修改它。

第二，函数末尾有：

```cpp
const
```

表示这个函数不会修改当前对象。

### 老师可能问：为什么 `distanceTo` 后面要加 `const`？

答：

> 因为计算两点距离只需要读取当前点和另一个点的坐标，不应该修改当前对象。加 `const` 后，编译器会限制函数内部不能修改成员变量，也允许常对象调用这个函数。

### 老师可能问：为什么 `distanceTo` 可以访问 `p.x`，`x` 不是 private 吗？

答：

> `private` 限制的是类外访问。同一个类的成员函数可以访问同类对象的私有成员，所以 `Point::distanceTo` 可以访问另一个 `Point` 对象 `p` 的 `x` 和 `y`。

这是很容易加分的回答。

------

# 5. `Triangle` 类：组合关系

源码核心结构：

```cpp
class Triangle {
private:
    Point p1;
    Point p2;
    Point p3;
    int id;

public:
    explicit Triangle(int triangle_id) : p1(), p2(), p3(), id(triangle_id) {}
    ~Triangle();

    void inputVertices();
    void getSides(double& a, double& b, double& c) const;
    double getPerimeter() const;
    double getArea() const;
};
```

这里 `Triangle` 中有三个 `Point` 成员：

```cpp
Point p1;
Point p2;
Point p3;
```

这说明三角形 **拥有三个点**，所以是组合关系：

```text
Triangle has-a Point
```

不是继承关系：

```text
Triangle is-a Point   // 错误
```

### 老师可能问：`Triangle` 和 `Point` 是什么关系？

答：

> 是组合关系，不是继承关系。因为三角形不是一种点，而是由三个点组成，所以 `Triangle` 类中包含三个 `Point` 对象作为成员，体现 has-a 关系。

------

## 5.1 `Triangle` 构造函数与组合类初始化

源码：

```cpp
explicit Triangle(int triangle_id) : p1(), p2(), p3(), id(triangle_id) {
    cout << "=> [构造 Triangle] 三角形 " << id
         << " 构造完成，对象地址: " << this << endl;
    pauseForObservation();
}
```

构造 `Triangle` 时，并不是先执行函数体，而是先构造成员对象：

```text
p1 -> p2 -> p3 -> Triangle 构造函数体
```

而且成员构造顺序取决于它们在类中声明的顺序：

```cpp
Point p1;
Point p2;
Point p3;
```

所以顺序是 `p1`、`p2`、`p3`。

教学文档中也强调组合类构造时，构造函数不仅要初始化基本成员，也要初始化对象成员；对象成员先构造，再执行本类构造函数体。

### 老师可能问：创建 `Triangle t1(1)` 时，构造顺序是什么？

答：

> 先构造 `Triangle` 的三个成员对象 `p1`、`p2`、`p3`，它们都是 `Point` 对象，默认坐标为 `(1,1)`；三个 `Point` 构造完成后，才执行 `Triangle` 构造函数体，输出三角形构造完成信息。

### 老师可能问：为什么 `p1()`、`p2()`、`p3()` 都会调用默认构造？

答：

> 因为它们是 `Point` 类型的成员对象，在 `Triangle` 对象创建时必须先被构造。这里初始化列表中写了 `p1(), p2(), p3()`，表示调用 `Point` 的默认构造函数，而 `Point` 默认坐标是 `(1,1)`。

------

## 5.2 `Triangle` 析构函数与析构顺序

源码：

```cpp
~Triangle() {
    cout << "=> [析构 Triangle] 三角形 " << id
         << " 开始析构，对象地址: " << this << endl;
    pauseForObservation();
}
```

析构顺序和构造相反。对于一个 `Triangle` 对象，销毁时大致是：

```text
先执行 Triangle 析构函数体
再析构成员对象 p3
再析构成员对象 p2
最后析构成员对象 p1
```

而在 `main()` 中：

```cpp
{
    Triangle t1(1);
    Triangle t2(2);
    ...
}
```

`t1` 和 `t2` 都是局部对象，离开这个代码块时会自动析构。局部对象通常按照创建的相反顺序析构，所以先析构 `t2`，再析构 `t1`。

### 老师可能问：为什么先析构 `t2` 再析构 `t1`？

答：

> 因为 `t1` 和 `t2` 都是同一作用域中的局部对象，构造顺序是先 `t1` 后 `t2`，离开作用域时析构顺序与构造顺序相反，所以先析构 `t2`，再析构 `t1`。

### 老师可能问：一个 `Triangle` 内部三个点的析构顺序是什么？

答：

> 先执行 `Triangle` 的析构函数体，然后按成员声明顺序的逆序析构成员对象，所以是 `p3`、`p2`、`p1`。

------

# 6. 三角形输入与合法性判断

源码：

```cpp
void inputVertices() {
    while (true) {
        cout << "\n请输入三角形 " << id << " 的三个顶点坐标：" << endl;
        p1.input("顶点 A");
        p2.input("顶点 B");
        p3.input("顶点 C");

        if (getArea() > 1e-8) {
            break;
        }

        cout << "这三个点无法构成有效三角形，请重新输入。" << endl;
    }
}
```

输入三个顶点后，用面积判断是否为有效三角形：

```cpp
if (getArea() > 1e-8)
```

如果三点共线，面积为 0 或接近 0，就要求重新输入。

### 老师可能问：为什么不用“三边之和大于第三边”判断？

答：

> 也可以用三边关系判断。我这里已经通过 `getArea()` 计算海伦公式面积，如果面积接近 0，说明三点共线或退化，不能构成有效三角形。用 `1e-8` 是为了处理浮点误差。

### 老师可能问：`1e-8` 是什么？

答：

> 它是一个很小的误差阈值。浮点数计算可能出现极小误差，所以不能简单用 `area == 0` 判断，而是判断面积是否大于一个很小的数。

------

# 7. `getSides`：引用参数返回三条边

源码：

```cpp
void getSides(double& a, double& b, double& c) const {
    a = p1.distanceTo(p2);
    b = p2.distanceTo(p3);
    c = p3.distanceTo(p1);
}
```

这个函数一次返回三条边长：

```text
a = p1 到 p2
b = p2 到 p3
c = p3 到 p1
```

因为 C++ 函数直接返回值只能返回一个对象或一个值，所以这里用引用参数把三个边长带回调用处。

### 老师可能问：为什么 `getSides` 用引用参数？

答：

> 因为需要一次得到三条边长。用三个 `double&` 参数可以让函数内部直接修改调用处传入的变量，从而返回多个结果。

### 老师可能问：为什么 `getSides` 是 `const` 成员函数？

答：

> 因为它只读取三个顶点并计算边长，不修改三角形对象，所以应该声明为 `const`。

------

# 8. `getPerimeter`：周长计算

源码：

```cpp
double getPerimeter() const {
    double a, b, c;
    getSides(a, b, c);
    return a + b + c;
}
```

这个函数逻辑清晰：

```text
先求三边
再求和
返回周长
```

### 老师可能问：为什么不直接在 `getPerimeter` 里写三次距离？

答：

> 因为 `getSides()` 已经封装了求三条边的逻辑，`getPerimeter()` 调用它可以避免重复代码。后面 `getArea()` 和 `areCongruent()` 也需要三边，所以统一封装更清楚。

------

# 9. `getArea`：海伦公式与浮点误差处理

源码：

```cpp
double getArea() const {
    double a, b, c;
    getSides(a, b, c);

    double half_perimeter = (a + b + c) / 2.0;
    double area_square =
        half_perimeter * (half_perimeter - a) * (half_perimeter - b) * (half_perimeter - c);

    if (area_square < 0 && area_square > -1e-8) {
        area_square = 0;
    }

    return area_square <= 0 ? 0 : sqrt(area_square);
}
```

这里使用海伦公式：

```text
s = (a + b + c) / 2
area = sqrt(s(s-a)(s-b)(s-c))
```

代码中 `half_perimeter` 就是半周长 `s`。

因为浮点计算可能出现极小负数，比如理论上应该是 0，但计算结果是 `-0.000000001`，所以源码做了修正：

```cpp
if (area_square < 0 && area_square > -1e-8) {
    area_square = 0;
}
```

### 老师可能问：为什么 `area_square` 可能小于 0？

答：

> 按数学公式，合法三角形的 `area_square` 应该非负。但浮点数计算有误差，特别是接近退化三角形时，可能出现一个极小的负数。所以我对接近 0 的负数做修正，避免 `sqrt` 对负数开方出错。

### 老师可能问：为什么返回时写 `area_square <= 0 ? 0 : sqrt(area_square)`？

答：

> 如果面积平方小于等于 0，说明三角形退化或无法形成有效面积，返回 0；否则返回平方根，也就是实际面积。

------

# 10. `areCongruent`：全等判断

源码：

```cpp
bool areCongruent(const Triangle& t1, const Triangle& t2) {
    double sides1[3];
    double sides2[3];

    t1.getSides(sides1[0], sides1[1], sides1[2]);
    t2.getSides(sides2[0], sides2[1], sides2[2]);

    sort(sides1, sides1 + 3);
    sort(sides2, sides2 + 3);

    const double epsilon = 1e-6;
    for (int i = 0; i < 3; ++i) {
        if (fabs(sides1[i] - sides2[i]) > epsilon) {
            return false;
        }
    }

    return true;
}
```

这个函数使用的是 **SSS 全等判定**：

```text
如果两个三角形三条边分别相等，则两个三角形全等。
```

但输入顶点顺序可能不同，所以先把三条边排序：

```cpp
sort(sides1, sides1 + 3);
sort(sides2, sides2 + 3);
```

然后逐一比较排序后的三条边。

因为边长是 `double`，不能直接用 `==` 比较，所以用误差：

```cpp
fabs(sides1[i] - sides2[i]) > epsilon
```

### 老师可能问：为什么判断全等前要排序？

答：

> 因为两个三角形输入顶点的顺序可能不同，三条边计算出来的顺序也可能不同。排序后，最短边对最短边，中间边对中间边，最长边对最长边，就可以逐一比较。

### 老师可能问：为什么不用 `==` 比较两个 `double`？

答：

> 浮点数计算存在精度误差，两个理论上相等的边长，计算后可能有极小差异。所以用 `fabs(diff) <= epsilon` 判断近似相等。

### 老师可能问：为什么参数用 `const Triangle&`？

答：

> `areCongruent` 只需要读取两个三角形的边长，不修改对象。用引用可以避免复制整个 `Triangle` 对象，用 `const` 可以保证函数不会修改实参。

------

# 11. `main()` 与对象生命周期

源码中关键结构：

```cpp
{
    Triangle t1(1);
    Triangle t2(2);

    t1.inputVertices();
    t2.inputVertices();

    ...
}
```

这里特意用了一对大括号创建局部作用域。这样当程序执行到右大括号时，`t1` 和 `t2` 生命周期结束，析构函数自动调用。

### 验收时可以这样讲：

> 我把 `t1` 和 `t2` 放在一个局部代码块中，是为了让它们在离开作用域时自动析构，方便观察析构顺序。对象从定义处开始生命周期，到所在作用域结束时销毁。

第 4 份教学文档也强调，对象从创建到撤销的这段时间就是生存期；在生存期内可以调用成员函数，离开作用域后对象销毁。

------

# 12. 构造与析构顺序完整讲解

假设运行：

```cpp
Triangle t1(1);
Triangle t2(2);
```

创建 `t1` 时：

```text
构造 t1.p1
构造 t1.p2
构造 t1.p3
执行 Triangle t1 构造函数体
```

创建 `t2` 时：

```text
构造 t2.p1
构造 t2.p2
构造 t2.p3
执行 Triangle t2 构造函数体
```

离开作用域时，析构顺序相反：

```text
执行 Triangle t2 析构函数体
析构 t2.p3
析构 t2.p2
析构 t2.p1

执行 Triangle t1 析构函数体
析构 t1.p3
析构 t1.p2
析构 t1.p1
```

现场答辩可以直接说：

> 构造时先构造成员对象，再执行本类构造函数体；析构时先执行本类析构函数体，再按成员声明逆序析构成员对象。多个局部对象之间则按构造的相反顺序析构。

------

# 13. 知识点映射表

| 课程章节    | 知识点                     | 源码体现                                          | 验收讲法                   |
| ----------- | -------------------------- | ------------------------------------------------- | -------------------------- |
| 02 C++ 基础 | 函数、输入输出、数组、排序 | `cin/cout`、`double sides[3]`、`sort`             | 用基础语法支撑类方法实现   |
| 03 类与对象 | 类定义                     | `class Point`、`class Triangle`                   | 把点和三角形抽象为类       |
| 03 类与对象 | 封装                       | `private double x, y;`、`private Point p1,p2,p3;` | 外部通过 public 方法访问   |
| 03 类与对象 | 构造函数                   | `Point(...)`、`Triangle(...)`                     | 对象创建时初始化状态       |
| 03 类与对象 | 析构函数                   | `~Point()`、`~Triangle()`                         | 对象生命周期结束时自动调用 |
| 03 类与对象 | 类的组合                   | `Triangle` 包含三个 `Point`                       | 三角形 has-a 三个点        |
| 04 程序结构 | 对象生存期                 | `main` 中局部代码块                               | 离开作用域自动析构         |
| 04 程序结构 | `const` 成员函数           | `distanceTo()`、`getArea()`、`getPerimeter()`     | 只读函数不修改对象         |
| 04 程序结构 | `const` 引用参数           | `const Point&`、`const Triangle&`                 | 避免拷贝，防止修改         |
| 07 命名空间 | 匿名命名空间               | `namespace { pauseForObservation() }`             | 辅助函数只在当前文件可见   |
| 06 指针基础 | `this` 指针                | 构造/析构中输出 `this`                            | 观察当前对象地址           |
| 数值计算    | 浮点误差                   | `epsilon`、`1e-8`                                 | 避免直接比较 double        |

------

# 14. 现场演示建议

## 14.1 编译方式

Windows MinGW：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic exp-2.1.cpp -o exp-2.1.exe
```

运行：

```bash
.\exp-2.1.exe
```

因为源码使用了：

```cpp
#include <windows.h>
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
system("pause");
```

所以更适合 Windows 控制台环境。跨平台时需要移除 Windows 相关代码。

------

## 14.2 跳过暂停的方式

源码中支持：

```cpp
NO_PAUSE
```

如果不想每次构造/析构都暂停，可以在 Windows CMD 中运行：

```bash
set NO_PAUSE=1
exp-2.1.exe
```

或者 PowerShell：

```powershell
$env:NO_PAUSE=1
.\exp-2.1.exe
```

答辩时可以说：

> 为了观察构造和析构顺序，我默认保留暂停；如果现场演示需要快一点，可以设置 `NO_PAUSE` 环境变量跳过暂停。

------

## 14.3 推荐演示输入

为了快速展示“全等三角形”，建议输入两个 3-4-5 三角形。

三角形 1：

```text
0 0
3 0
0 4
```

三角形 2：

```text
1 1
4 1
1 5
```

预期结果：

```text
三角形 1 周长：12.00，面积：6.00
三角形 2 周长：12.00，面积：6.00
判断结果：这两个三角形全等。
```

如果想展示“不全等”，第二个三角形可以输入：

```text
0 0
2 0
0 2
```

预期会输出不全等。

------

# 15. 现场讲解稿

你可以按下面这段直接讲：

> 这个实验主要体现类与对象。我定义了 `Point` 类表示二维点，坐标 `x` 和 `y` 是 private 成员，外部不能直接访问，只能通过成员函数输入和计算距离。
>
> `Triangle` 类表示三角形，它内部包含三个 `Point` 对象 `p1`、`p2`、`p3`，所以 `Triangle` 和 `Point` 是组合关系，不是继承关系。
>
> 构造 `Triangle` 对象时，会先构造三个 `Point` 成员，再执行 `Triangle` 的构造函数体；析构时顺序相反，先执行 `Triangle` 析构函数体，再析构 `p3`、`p2`、`p1`。
>
> 周长和面积都是通过 `getSides()` 求三边后计算。面积使用海伦公式。判断全等时，我先取出两个三角形的三条边，排序后逐一比较，属于 SSS 判定。因为边长是浮点数，所以不用 `==` 直接比较，而是用 `epsilon` 误差范围判断。

------

# 16. 老师高频追问与标准回答

## 问题 1：这道题哪里体现了面向对象？

答：

> 我把点抽象成 `Point` 类，把三角形抽象成 `Triangle` 类。类中用成员变量保存对象状态，用成员函数表示对象行为。比如 `Point` 有坐标和距离计算行为，`Triangle` 有三个顶点和周长、面积、全等判断相关行为。数据通过 private 封装，外部通过 public 接口操作。

------

## 问题 2：`Point` 类中 `x` 和 `y` 为什么是 private？

答：

> 因为坐标是点对象的内部状态。设为 private 可以防止外部随意修改，外部只能通过成员函数输入或使用坐标，体现数据隐藏和封装。

------

## 问题 3：`Triangle` 为什么不是继承 `Point`？

答：

> 因为三角形不是一种点，而是由三个点组成。它们之间是 has-a 关系，也就是组合关系；继承适合 is-a 关系，例如卡车是一种汽车，汽车是一种交通工具。

------

## 问题 4：创建 `Triangle` 时为什么会先输出三个 `Point` 构造？

答：

> 因为 `Triangle` 中包含三个 `Point` 成员对象。创建组合类对象时，系统会先构造成员对象，再执行本类构造函数体，所以先看到三个 `Point` 构造，再看到 `Triangle` 构造。

------

## 问题 5：`Triangle` 析构时为什么先执行 `Triangle` 析构，再析构 `Point`？

答：

> 析构顺序和构造整体相反。对象销毁时先执行本类析构函数体，然后再销毁成员对象。成员对象按声明顺序的逆序析构，所以是 `p3`、`p2`、`p1`。

------

## 问题 6：为什么 `t2` 比 `t1` 先析构？

答：

> `t1` 和 `t2` 是同一作用域中的局部对象，构造顺序是先 `t1` 后 `t2`。离开作用域时，局部对象按相反顺序析构，所以先析构 `t2`，再析构 `t1`。

------

## 问题 7：`distanceTo` 为什么是 `const` 成员函数？

答：

> 它只计算两点距离，不修改当前点对象的坐标，所以声明为 `const`。这样可以保证函数内部不能修改成员变量，也能让常对象调用它。

------

## 问题 8：`distanceTo(const Point& p)` 为什么参数用 `const Point&`？

答：

> 引用避免复制 `Point` 对象，提高效率；`const` 表示函数不会修改传入的点对象。

------

## 问题 9：`distanceTo` 为什么能访问 `p.x`？

答：

> `x` 是 private，但 private 限制的是类外访问。同一个类的成员函数可以访问同类对象的 private 成员，所以 `Point::distanceTo` 可以访问另一个 `Point` 对象的 `x` 和 `y`。

------

## 问题 10：`getSides` 为什么用引用参数？

答：

> 因为函数要返回三条边长，而普通返回值只能直接返回一个值。使用 `double& a, double& b, double& c` 可以把三条边长都带回调用处。

------

## 问题 11：面积怎么算的？

答：

> 先通过 `getSides()` 得到三条边 `a`、`b`、`c`，再用海伦公式：`s=(a+b+c)/2`，面积为 `sqrt(s(s-a)(s-b)(s-c))`。

------

## 问题 12：为什么要处理 `area_square < 0 && area_square > -1e-8`？

答：

> 因为浮点计算可能产生极小误差。理论上接近 0 的结果可能算成一个很小的负数，如果直接开方会出错，所以把接近 0 的负数修正为 0。

------

## 问题 13：如何判断两个三角形全等？

答：

> 我使用 SSS 判定。先分别取出两个三角形的三条边，然后排序，保证最短边、中间边、最长边对应比较。三条边都在误差范围内相等，就判断全等。

------

## 问题 14：为什么判断全等时要排序？

答：

> 因为用户输入顶点顺序不同，计算出的三条边顺序可能不同。排序后可以按从小到大逐一比较，避免边的顺序影响判断。

------

## 问题 15：为什么比较 double 不用 `==`？

答：

> 浮点数计算有误差，两个理论上相等的边长可能有极小差异。用 `fabs(a-b) <= epsilon` 判断更合理。

------

## 问题 16：`Point` 没有动态内存，析构函数有什么用？

答：

> 从资源释放角度看，这个类可以不写析构函数。但题目要求观察构造和析构调用，所以我写析构函数输出对象地址和坐标，帮助解释对象生命周期。

------

## 问题 17：为什么 `Triangle` 构造函数前面写 `explicit`？

答：

> `explicit` 可以防止整数隐式转换成 `Triangle` 对象。例如避免出现 `Triangle t = 1;` 这种不清晰写法。这里 `Triangle(int triangle_id)` 只是用来设置编号，所以加 `explicit` 更安全。

------

## 问题 18：这道题中有没有动态内存？

答：

> 没有手动使用 `new/delete`。`Point` 和 `Triangle` 都是普通对象和成员对象，生命周期由作用域自动管理。这道题重点是类、对象、组合和构造析构顺序，不是动态内存管理。

------

# 17. 验收风险点与修正建议

| 风险点                       | 当前源码情况                                              | 验收时怎么说                                     | 是否必须改                     |
| ---------------------------- | --------------------------------------------------------- | ------------------------------------------------ | ------------------------------ |
| Windows 依赖                 | 使用 `windows.h`、`SetConsoleOutputCP`、`system("pause")` | 为 Windows 控制台中文显示和观察构造析构暂停服务  | Windows 验收不必改；跨平台需改 |
| 暂停次数多                   | 每个构造/析构都 `pause`                                   | 题目要求观察构造析构，源码也支持 `NO_PAUSE` 跳过 | 不必改                         |
| `Point` 析构函数没有释放资源 | 因为没有动态资源                                          | 析构函数主要用于观察生命周期                     | 不必改                         |
| 用面积判断三角形有效性       | `getArea() > 1e-8`                                        | 可判断三点是否退化，且考虑浮点误差               | 可接受                         |
| 全等只按 SSS 判断            | 排序三边后比较                                            | SSS 是三角形全等充分条件                         | 可接受                         |
| `double sides[3]` 是普通数组 | 用于三条边，规模固定                                      | 简单清楚，不必用 vector                          | 不必改                         |
| `areCongruent` 是全局函数    | 不修改对象，只做两个对象关系判断                          | 可以作为工具函数，也可设计为成员函数             | 不必改                         |

------

# 18. 一分钟速背版

> 实验 2.1 是类与对象实验。我定义了 `Point` 类表示二维点，坐标 `x、y` 是 private 成员，默认构造为 `(1,1)`，并提供 `distanceTo()` 计算两点距离。
>
> `Triangle` 类包含三个 `Point` 成员 `p1、p2、p3`，所以它和 `Point` 是组合关系，不是继承关系。
>
> 创建 `Triangle` 时，先构造三个 `Point` 成员，再执行 `Triangle` 构造函数体；析构时先执行 `Triangle` 析构函数体，再按 `p3、p2、p1` 顺序析构成员对象。
>
> 周长通过三边求和，面积用海伦公式。判断全等时获取两个三角形的三条边，排序后用误差范围逐一比较，属于 SSS 判定。
>
> 本实验重点体现抽象、封装、组合、构造析构顺序、对象生命周期和 `const` 成员函数。

------

# 19. 本实验最可能被问的 5 个问题

1. **`Triangle` 和 `Point` 是继承还是组合？**
	是组合。三角形由三个点组成，属于 has-a 关系。
2. **创建 `Triangle` 时构造顺序是什么？**
	先构造 `p1、p2、p3` 三个 `Point` 成员，再执行 `Triangle` 构造函数体。
3. **析构顺序是什么？**
	多个局部对象按构造相反顺序析构；单个 `Triangle` 先执行自身析构函数体，再析构 `p3、p2、p1`。
4. **为什么 `distanceTo`、`getArea`、`getPerimeter` 后面加 `const`？**
	因为这些函数只读取对象状态，不修改对象。
5. **两个三角形怎么判断全等？**
	取出三条边，排序后逐一比较，三边都相等则全等；由于是浮点数，用 `epsilon` 误差比较。

------

# 20. 这份实验在最终课程体系中的位置

这份实验主要对应：

```text
03 类与对象：抽象、封装、构造函数、析构函数、组合
04 程序结构：对象生存期、const 成员函数、const 引用
02 C++ 基础：输入输出、函数、数组、排序、数学计算
07 命名空间：匿名命名空间
```

它是你后续 `Vector` 类、交通工具继承、多态实验的基础。你可以在验收中这样衔接：

> 实验 1 主要考察数组、指针和动态内存；实验 2.1 开始进入面向对象，把现实中的点和三角形抽象成类，并通过组合、封装和构造析构顺序体现类与对象的基本思想。