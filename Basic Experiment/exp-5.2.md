下面做 **第七份源码级验收准备：基础实验 5.2 `exp-5.2.cpp`——Point 类运算符重载**。

这份实验是基础实验的最后一题，重点考察 **运算符重载、函数重载、成员函数形式的 `operator+ / operator-`、`const` 成员函数、返回值对象、封装**。题目要求对 `Point` 类重载 `+` 和 `-`：既支持两个 `Point` 对象之间的加减，也支持 `Point` 对象与整数之间的加减，最后在主函数中创建多个点对象进行测试并输出结果。([GitHub](https://github.com/BurningUFO/OOP/blob/main/Basic Experiment/实验(基础题目)-面向对象程序设计与实践-2026春-发布版.md))

你的源码中 `Point` 类把坐标 `x、y` 设为 `private`，通过成员函数形式重载了 `operator+(const Point&)`、`operator+(int)`、`operator-(const Point&)`、`operator-(int)`，并通过 `print()` 输出结果；源码注释也明确写到：`p1 + p2` 本质上会调用 `p1.operator+(p2)`，当前成员函数版本支持 `Point + int`，如果要支持 `int + Point`，还需要写非成员重载。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

------

# 基础实验 5.2 源码级验收准备

## 1. 实验定位

文件：

```text
Basic Experiment/exp-5.2.cpp
```

实验主题：

```text
Point 类运算符重载
```

这道题的核心不是简单算坐标，而是证明你理解：

```text
为什么自定义类默认不能直接用 + 和 -
operator+ / operator- 的本质
成员函数形式的运算符重载
函数重载与运算符重载的关系
Point + Point 和 Point + int 的区别
为什么返回新对象
为什么成员函数后面加 const
为什么当前代码支持 p1 + 10，但不支持 10 + p1
```

课程文档中讲到，运算符重载与函数重载本质相同，只是重载的是 C++ 中已有的运算符；它是对已有运算符赋予多重含义，使自定义类型也能使用自然的运算表达式。

------

# 2. 题目要求与源码实现对照表

| 题目要求                             | 源码实现                                        | 验收说明                               |
| ------------------------------------ | ----------------------------------------------- | -------------------------------------- |
| 定义 `Point` 类，属性为坐标 `(x, y)` | `private: int x; int y;`                        | 坐标被封装，外部不能直接访问           |
| 重载 `+`，实现两个 `Point` 对象相加  | `Point operator+(const Point& other) const`     | `(x1+x2, y1+y2)`                       |
| 重载 `+`，实现 `Point` 与整数相加    | `Point operator+(int value) const`              | `(x+n, y+n)`                           |
| 重载 `-`，实现两个 `Point` 对象相减  | `Point operator-(const Point& other) const`     | `(x1-x2, y1-y2)`                       |
| 重载 `-`，实现 `Point` 与整数相减    | `Point operator-(int value) const`              | `(x-n, y-n)`                           |
| 运算结果返回新的 `Point` 对象        | 每个运算符函数都 `return Point(...)`            | 不修改原对象                           |
| 创建多个 `Point` 对象测试            | `Point p1(2,3); Point p2(5,7); Point p3(-1,4);` | 测试正数、负数、对象与整数             |
| 输出不同运算结果                     | `result1.print(...)` 等                         | 分组输出 Point-Point 和 Point-int 运算 |

------

# 3. 程序整体结构

你的程序结构很清楚：

```text
Point 类
  private:
    int x
    int y

  public:
    Point(int x_value = 0, int y_value = 0)
    operator+(const Point& other) const
    operator+(int value) const
    operator-(const Point& other) const
    operator-(int value) const
    print(const string& name) const

pauseAtEnd()
main()
  创建 p1, p2, p3
  测试 p1 + p2
  测试 p2 - p1
  测试 p1 + 10
  测试 p2 - 3
  测试 p1 + p3
  测试 p3 - 2
  输出结果
```

验收时可以先这样概括：

> 这个实验我定义了一个 `Point` 类表示二维点，坐标 `x`、`y` 是 private 成员。为了让 `Point` 对象能够像基本类型一样使用 `+` 和 `-`，我把 `+` 和 `-` 重载成 `Point` 的成员函数。`Point + Point` 表示两个坐标分别相加，`Point + int` 表示两个坐标都加同一个整数，减法同理。每次运算都返回一个新的 `Point` 对象，不修改原来的对象。

------

# 4. 核心代码讲解

## 4.1 `Point` 类：封装坐标

源码核心：

```cpp
class Point {
private:
    int x;
    int y;
```

这里 `x` 和 `y` 是 `private`，表示坐标是点对象的内部状态，类外不能直接访问。外部只能通过构造函数创建点，通过 `print()` 查看点，通过重载运算符得到新点。源码注释也明确写到，坐标设为 `private` 是为了体现封装，外部通过构造函数和 `print` 观察对象。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

### 老师可能问：为什么 `x` 和 `y` 要设为 private？

答：

> 因为坐标是 `Point` 对象的内部状态。设为 `private` 可以防止外部随意修改坐标，外部需要创建点时通过构造函数，需要查看点时通过 `print()`，需要运算时通过重载的 `+` 和 `-`。这体现了封装和数据隐藏。

------

## 4.2 构造函数：默认点和指定点

源码：

```cpp
Point(int x_value = 0, int y_value = 0) : x(x_value), y(y_value) {}
```

这里用了默认参数：

```cpp
x_value = 0
y_value = 0
```

所以既可以写：

```cpp
Point p;
```

表示默认点 `(0,0)`，也可以写：

```cpp
Point p1(2, 3);
```

表示点 `(2,3)`。

### 老师可能问：为什么这里使用初始化列表？

答：

> 初始化列表可以在对象创建时直接初始化成员变量。这里 `x(x_value), y(y_value)` 表示 `Point` 对象一创建，坐标就已经有确定值，比在构造函数体内再赋值更直接。

------

# 5. `operator+`：重载加法运算符

## 5.1 `Point + Point`

源码：

```cpp
Point operator+(const Point& other) const {
    return Point(x + other.x, y + other.y);
}
```

这个函数支持：

```cpp
Point result1 = p1 + p2;
```

本质上相当于：

```cpp
Point result1 = p1.operator+(p2);
```

课程文档中也说明，二元运算符作为成员函数重载时，`a + b` 相当于 `a.A::operator+(b)`，其中左操作数 `a` 是当前对象。

假设：

```cpp
p1 = (2, 3)
p2 = (5, 7)
```

那么：

```cpp
p1 + p2 = (2 + 5, 3 + 7) = (7, 10)
```

### 老师可能问：`p1 + p2` 本质上调用了什么？

答：

> 因为我把 `operator+` 重载成了 `Point` 的成员函数，所以 `p1 + p2` 本质上调用的是 `p1.operator+(p2)`。左操作数 `p1` 是当前对象，右操作数 `p2` 作为参数 `other` 传入。

------

## 5.2 为什么参数是 `const Point& other`

源码：

```cpp
Point operator+(const Point& other) const
```

这里有两个 `const` 相关点。

第一个是参数：

```cpp
const Point& other
```

表示右操作数通过引用传入，避免复制；`const` 保证不会修改右操作数。

第二个是成员函数末尾：

```cpp
const
```

表示这个运算不会修改当前对象，也就是不会修改左操作数 `p1`。

### 老师可能问：为什么参数用 `const Point&`？

答：

> 引用可以避免复制对象，`const` 保证函数内部不会修改右操作数。加法运算只需要读取另一个点的坐标，不应该改变它。

### 老师可能问：为什么函数后面还要加 `const`？

答：

> 函数后面的 `const` 表示不会修改当前对象。比如 `p1 + p2` 只是根据 `p1` 和 `p2` 的坐标生成一个新点，不应该改变 `p1` 本身。

------

## 5.3 为什么能访问 `other.x`

`x` 是 `private`，但源码中有：

```cpp
return Point(x + other.x, y + other.y);
```

这是合法的。

### 老师可能问：`other.x` 是 private，为什么这里能访问？

答：

> `private` 限制的是类外访问。`operator+` 是 `Point` 类的成员函数，同一个类的成员函数可以访问任意 `Point` 对象的 private 成员，所以可以访问 `other.x` 和 `other.y`。

------

## 5.4 `Point + int`

源码：

```cpp
Point operator+(int value) const {
    return Point(x + value, y + value);
}
```

这个函数支持：

```cpp
Point result3 = p1 + 10;
```

假设：

```cpp
p1 = (2, 3)
```

那么：

```cpp
p1 + 10 = (12, 13)
```

这里 `operator+` 有两个版本：

```cpp
Point operator+(const Point& other) const;
Point operator+(int value) const;
```

这就是函数重载：函数名相同，参数类型不同。源码注释也明确写到：`operator+` 有 `Point` 参数版本和 `int` 参数版本，`operator-` 同理。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

### 老师可能问：这里哪里体现了函数重载？

答：

> `operator+` 有两个同名函数，一个参数是 `const Point&`，用于 `Point + Point`；另一个参数是 `int`，用于 `Point + int`。函数名相同、参数类型不同，所以这是函数重载。`operator-` 也一样。

------

# 6. `operator-`：重载减法运算符

## 6.1 `Point - Point`

源码：

```cpp
Point operator-(const Point& other) const {
    return Point(x - other.x, y - other.y);
}
```

支持：

```cpp
Point result2 = p2 - p1;
```

假设：

```cpp
p2 = (5, 7)
p1 = (2, 3)
```

那么：

```cpp
p2 - p1 = (5 - 2, 7 - 3) = (3, 4)
```

### 老师可能问：`p2 - p1` 的语义是什么？

答：

> 我定义的语义是坐标分别相减，也就是 `(x2 - x1, y2 - y1)`。所以 `p2 - p1` 得到一个新点或向量形式的坐标差。

------

## 6.2 `Point - int`

源码：

```cpp
Point operator-(int value) const {
    return Point(x - value, y - value);
}
```

支持：

```cpp
Point result4 = p2 - 3;
```

假设：

```cpp
p2 = (5, 7)
```

那么：

```cpp
p2 - 3 = (2, 4)
```

### 老师可能问：为什么 `Point - int` 是两个坐标都减同一个整数？

答：

> 这是我给这个运算定义的语义。因为 `Point` 有两个坐标，所以让整数同时作用于 `x` 和 `y`，即 `(x-n, y-n)`。这个语义和题目要求一致。

------

# 7. 为什么返回新对象，而不是修改原对象

所有运算符函数都返回：

```cpp
return Point(...);
```

而不是：

```cpp
x += ...
y += ...
return *this;
```

源码注释也说明，运算结果返回新的 `Point`，不改变参与运算的原始点。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

### 老师可能问：为什么 `operator+` 返回新对象，不直接修改 `p1`？

答：

> 加法和减法通常表示计算结果，不应该改变参与运算的原对象。比如 `p1 + p2` 之后，`p1` 和 `p2` 应该保持原来的坐标，结果放在新的 `Point` 对象中。如果要修改当前对象，更适合重载 `operator+=` 或 `operator-=`。

------

# 8. 成员函数形式的限制：为什么不支持 `10 + p1`

当前代码支持：

```cpp
p1 + 10
p2 - 3
```

但不支持：

```cpp
10 + p1
```

原因是当前重载是成员函数形式。成员函数形式要求左操作数必须是当前类对象。

也就是说：

```cpp
p1 + 10
```

可以转成：

```cpp
p1.operator+(10)
```

但：

```cpp
10 + p1
```

左操作数是 `int`，`int` 不是 `Point`，不能调用 `int.operator+(Point)`。

源码注释也明确写到：成员函数版本支持 `Point + int`；如果要支持 `int + Point`，还需要再写非成员重载。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

课程文档也说明，运算符重载可以重载为类成员函数或友元函数；若运算符函数只访问 public 成员，则无须是友元。

### 老师可能问：为什么当前代码不支持 `10 + p1`？

答：

> 因为我把 `operator+` 写成了 `Point` 的成员函数，成员函数形式要求左操作数是 `Point` 对象。`p1 + 10` 可以解释为 `p1.operator+(10)`，但 `10 + p1` 的左操作数是 `int`，无法调用 `Point` 的成员函数。如果要支持 `10 + p1`，需要再写一个非成员函数版本，例如 `Point operator+(int value, const Point& p)`。

可扩展写法：

```cpp
Point operator+(int value, const Point& p) {
    return p + value;
}
```

不过当前题目只要求 `Point` 对象与整数相加，一般验收时能解释这一点即可。

------

# 9. 为什么没有使用 friend

当前运算符都是成员函数：

```cpp
Point operator+(const Point& other) const
Point operator+(int value) const
Point operator-(const Point& other) const
Point operator-(int value) const
```

没有写：

```cpp
friend Point operator+(...);
```

### 老师可能问：为什么不用友元函数？

答：

> 因为这些运算都可以自然地写成成员函数形式，左操作数都是 `Point` 对象。成员函数本来就可以访问 `Point` 的 private 成员，所以不需要 friend。friend 会扩大访问权限，可能破坏封装，只有在成员函数形式不方便，比如要支持 `int + Point`，或者左操作数不是当前类对象时，才考虑非成员或友元函数。

------

# 10. `print` 函数：只读输出

源码：

```cpp
void print(const string& name) const {
    cout << name << " = (" << x << ", " << y << ")" << endl;
}
```

这个函数只是输出当前点，不修改坐标，所以加了 `const`。

### 老师可能问：为什么 `print` 后面加 `const`？

答：

> `print` 只读取 `x` 和 `y`，并输出到屏幕，不修改对象状态，所以声明为 `const` 成员函数。这样可以保证输出操作不会改变对象，也能让常对象调用它。

------

# 11. 主函数测试逻辑

源码中创建了三个原始点：

```cpp
Point p1(2, 3);
Point p2(5, 7);
Point p3(-1, 4);
```

然后测试：

```cpp
Point result1 = p1 + p2;
Point result2 = p2 - p1;
Point result3 = p1 + 10;
Point result4 = p2 - 3;
Point result5 = p1 + p3;
Point result6 = p3 - 2;
```

这些测试覆盖了题目要求的全部情况：`Point + Point`、`Point - Point`、`Point + int`、`Point - int`。源码中也按“原始点对象”“Point 与 Point 运算”“Point 与整数运算”分组输出。([GitHub](https://raw.githubusercontent.com/BurningUFO/OOP/main/Basic Experiment/exp-5.2.cpp))

## 预期计算结果

```text
p1 = (2, 3)
p2 = (5, 7)
p3 = (-1, 4)

p1 + p2 = (7, 10)
p2 - p1 = (3, 4)
p1 + 10 = (12, 13)
p2 - 3 = (2, 4)
p1 + p3 = (1, 7)
p3 - 2 = (-3, 2)
```

验收时可以拿其中一两个解释：

> 例如 `p1 + p2` 实际调用 `p1.operator+(p2)`，计算结果是 `(2+5, 3+7)`，所以输出 `(7,10)`。

------

# 12. 运算符重载规则与本实验对应

课程文档中列出运算符重载限制：只能重载 C++ 语言中已有的运算符，不能臆造新运算符；不能改变原运算符的优先级和结合性；不能改变操作数个数；重载后的运算符至少有一个操作数是自定义类型。

本实验正好满足这些规则：

| 规则                       | 本实验体现                                            |
| -------------------------- | ----------------------------------------------------- |
| 只能重载已有运算符         | 重载已有的 `+` 和 `-`                                 |
| 不能改变优先级和结合性     | `p1 + p2 - p3` 仍按原有 `+/-` 规则理解                |
| 不能改变操作数个数         | 二元 `+` 仍然有两个操作数                             |
| 至少一个操作数是自定义类型 | `Point + Point`、`Point + int` 中至少有一个是 `Point` |
| 运算语义应自然             | 坐标分别加减，符合直觉                                |

### 老师可能问：运算符重载能不能发明一个 `**` 运算符？

答：

> 不能。运算符重载只能重载 C++ 中已有的运算符，不能臆造新运算符，也不能改变原运算符的优先级、结合性和操作数个数。

------

# 13. 知识点映射表

| 课程章节      | 知识点           | 源码体现                                             | 验收讲法                          |
| ------------- | ---------------- | ---------------------------------------------------- | --------------------------------- |
| 02 C++ 基础   | 函数重载         | `operator+` 有 `Point` 版本和 `int` 版本             | 同名函数，参数类型不同            |
| 03 类与对象   | 类和封装         | `class Point`，`private int x, y`                    | 坐标封装在类内部                  |
| 03 类与对象   | 构造函数         | `Point(int x_value = 0, int y_value = 0)`            | 创建对象时初始化坐标              |
| 04 程序结构   | `const` 成员函数 | `operator+`、`operator-`、`print` 后加 `const`       | 运算和输出不修改对象              |
| 05 运算符重载 | 成员函数重载     | `Point operator+(...) const`                         | `p1+p2` 等价于 `p1.operator+(p2)` |
| 05 运算符重载 | 返回新对象       | `return Point(...)`                                  | 加减运算生成新点，不改变原点      |
| 05 运算符重载 | 规则限制         | 只重载已有 `+`、`-`                                  | 不改变优先级、结合性、操作数个数  |
| 07 命名空间   | 标准库命名空间   | `using namespace std;`                               | 小实验中方便使用 `cout/string`    |
| 工程实践      | 平台相关         | `windows.h`、`SetConsoleOutputCP`、`system("pause")` | Windows 控制台中文显示和暂停      |

------

# 14. 现场演示建议

## 14.1 编译方式

Windows MinGW：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic exp-5.2.cpp -o exp-5.2.exe
```

运行：

```bash
.\exp-5.2.exe
```

该源码包含：

```cpp
#include <windows.h>
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
system("pause");
```

所以它更适合 Windows 控制台环境。如果在 Linux/macOS 编译，需要去掉 Windows 相关代码。

------

## 14.2 跳过暂停

源码支持 `NO_PAUSE`：

CMD：

```bash
set NO_PAUSE=1
exp-5.2.exe
```

PowerShell：

```powershell
$env:NO_PAUSE=1
.\exp-5.2.exe
```

------

## 14.3 现场重点看哪几组输出

重点看三组：

```text
原始点对象：
p1 = (2, 3)
p2 = (5, 7)
p3 = (-1, 4)

Point 与 Point 运算：
p1 + p2 = (7, 10)
p2 - p1 = (3, 4)
p1 + p3 = (1, 7)

Point 与整数运算：
p1 + 10 = (12, 13)
p2 - 3 = (2, 4)
p3 - 2 = (-3, 2)
```

------

# 15. 现场讲解稿

你可以按下面这段直接讲：

> 这个实验是 `Point` 类的运算符重载。`Point` 类有两个 private 成员 `x` 和 `y`，表示二维点坐标。为了让自定义的 `Point` 对象能够像基本类型一样使用 `+` 和 `-`，我把 `operator+` 和 `operator-` 重载成了 `Point` 的成员函数。
>
> 其中 `operator+(const Point& other)` 实现两个点坐标分别相加，`operator+(int value)` 实现点对象的两个坐标都加同一个整数，减法同理。因为这几个函数只是读取当前对象和参数对象的坐标，不修改原对象，所以都声明为 `const` 成员函数。
>
> 每个运算符函数都返回一个新的 `Point` 对象，不修改参与运算的原始点。例如 `p1 + p2` 本质上调用 `p1.operator+(p2)`，返回 `(p1.x+p2.x, p1.y+p2.y)`。
>
> 当前代码使用的是成员函数形式，因此支持 `Point + int`，也就是 `p1 + 10`，但不支持 `10 + p1`。如果要支持 `int + Point`，需要再写一个非成员函数或友元函数版本。
>
> 本实验同时体现了函数重载，因为 `operator+` 有 `Point` 参数版本和 `int` 参数版本，`operator-` 也是这样。

------

# 16. 老师高频追问与标准回答

## 问题 1：这道题主要考察什么？

答：

> 主要考察运算符重载和函数重载。通过重载 `operator+` 和 `operator-`，让自定义的 `Point` 对象能够使用 `+` 和 `-` 完成坐标运算。

------

## 问题 2：为什么自定义类默认不能直接用 `+` 和 `-`？

答：

> C++ 内置的 `+` 和 `-` 默认知道如何处理基本类型，比如 `int`、`double`，但不知道两个 `Point` 对象相加应该是什么含义。通过运算符重载，我告诉编译器 `Point + Point` 和 `Point + int` 应该如何计算。

------

## 问题 3：`p1 + p2` 本质上调用什么？

答：

> 因为 `operator+` 是成员函数，所以 `p1 + p2` 本质上调用 `p1.operator+(p2)`。左操作数 `p1` 是当前对象，右操作数 `p2` 是参数。

------

## 问题 4：`Point + Point` 的计算规则是什么？

答：

> 两个坐标分别相加。也就是 `(x1+x2, y1+y2)`。

------

## 问题 5：`Point + int` 的计算规则是什么？

答：

> 点对象的两个坐标都加这个整数，也就是 `(x+n, y+n)`。

------

## 问题 6：`Point - Point` 的计算规则是什么？

答：

> 两个坐标分别相减，也就是 `(x1-x2, y1-y2)`。

------

## 问题 7：为什么运算符函数后面加 `const`？

答：

> 因为加法、减法只读取对象坐标并返回新对象，不修改当前对象。所以声明为 `const` 成员函数，保证不会改变左操作数。

------

## 问题 8：为什么 `operator+(const Point& other)` 的参数用引用？

答：

> 引用避免复制对象，提高效率；`const` 保证不会修改右操作数。

------

## 问题 9：为什么返回 `Point`，不是 `Point&`？

答：

> 因为加法和减法的结果是一个新对象，不是当前对象本身。如果返回引用，可能引用局部临时对象，导致悬空引用。返回 `Point` 值更安全，也符合运算语义。

------

## 问题 10：为什么不直接修改 `p1`？

答：

> `p1 + p2` 按常规语义应该产生新结果，不应该改变 `p1` 或 `p2`。如果想修改当前对象，应重载 `operator+=`，而不是 `operator+`。

------

## 问题 11：这里哪里体现函数重载？

答：

> `operator+` 有两个版本：一个参数是 `const Point&`，一个参数是 `int`。它们函数名相同，但参数类型不同，所以是函数重载。`operator-` 同理。

------

## 问题 12：当前代码支持 `10 + p1` 吗？

答：

> 不支持。因为当前 `operator+` 是 `Point` 的成员函数，要求左操作数是 `Point` 对象。`p1 + 10` 可以调用 `p1.operator+(10)`，但 `10 + p1` 的左操作数是 `int`，无法调用 `Point` 的成员函数。

------

## 问题 13：如果要支持 `10 + p1`，怎么写？

答：

> 需要写一个非成员函数，例如：

```cpp
Point operator+(int value, const Point& p) {
    return p + value;
}
```

> 如果这个非成员函数需要直接访问 private 成员，可以声明为 friend；如果能通过 public 接口完成，就不必使用 friend。

------

## 问题 14：为什么这里没有使用 friend？

答：

> 因为当前的 `Point + Point`、`Point + int`、`Point - Point`、`Point - int` 都可以自然地写成成员函数，成员函数本来就能访问 private 成员，所以不需要 friend。friend 会扩大访问权限，一般不应滥用。

------

## 问题 15：运算符重载能不能改变 `+` 的优先级？

答：

> 不能。运算符重载不能改变原运算符的优先级、结合性和操作数个数，只是给已有运算符增加对自定义类型的含义。

------

## 问题 16：能不能发明一个新的运算符，比如 `**`？

答：

> 不能。只能重载 C++ 中已有的运算符，不能臆造新运算符。

------

## 问题 17：为什么 `other.x` 可以访问？`x` 不是 private 吗？

答：

> `private` 限制的是类外访问。同一个类的成员函数可以访问该类任意对象的 private 成员，所以 `Point::operator+` 可以访问 `other.x` 和 `other.y`。

------

## 问题 18：为什么 `print` 不用重载 `<<`？

答：

> 当前题目要求测试运算符重载的 `+` 和 `-`，所以我用简单的 `print()` 输出结果。更完整的设计可以重载输出运算符 `operator<<`，让代码支持 `cout << p1`，但这不是当前题目的必须要求。

------

## 问题 19：这道题有没有动态内存和析构函数问题？

答：

> 没有。`Point` 只有两个 `int` 成员，没有 `new` 出来的资源，所以不需要自定义析构函数、拷贝构造函数或赋值运算符。默认生成的版本已经足够。

------

## 问题 20：这道题和实验 5.1 的关系是什么？

答：

> 实验 5.1 是虚函数和抽象类，属于运行时多态；实验 5.2 是运算符重载，属于编译期根据参数类型选择合适函数。二者都属于“多态性”的体现，但实现机制不同。

------

# 17. 验收风险点与修正建议

| 风险点                      | 当前源码情况                                              | 验收时怎么说                                      | 是否必须改                     |
| --------------------------- | --------------------------------------------------------- | ------------------------------------------------- | ------------------------------ |
| 不支持 `int + Point`        | 只写了成员函数版本                                        | 成员函数要求左操作数是 `Point`；可扩展非成员版本  | 不必改，能解释即可             |
| 没有重载 `operator<<`       | 使用 `print()` 输出                                       | 题目只要求重载 `+` 和 `-`，`print()` 足够展示结果 | 不必改                         |
| 没有友元函数                | 全部是成员函数                                            | 当前成员函数能访问 private，不需要 friend         | 不必改                         |
| Windows 依赖                | 使用 `windows.h`、`SetConsoleOutputCP`、`system("pause")` | 为 Windows 控制台中文显示和暂停服务               | Windows 验收不必改；跨平台需改 |
| 使用 `using namespace std;` | 小实验中直接使用                                          | 方便写 `cout`、`string`；大项目中可改成 `std::`   | 不必改                         |
| 没有析构函数                | `Point` 无动态资源                                        | 默认析构足够                                      | 不必改                         |
| 坐标为 `int`                | 题目未要求浮点坐标                                        | 整数坐标便于演示加减                              | 不必改                         |

------

# 18. 可选优化说明

如果老师问“还能怎么优化”，可以答：

> 可以补充非成员版本的 `operator+(int, const Point&)` 和 `operator-(int, const Point&)`，让表达式 `10 + p1` 或 `10 - p1` 也能使用。还可以重载输出运算符 `operator<<`，让点对象能直接用 `cout << p1` 输出。当前实验重点是 `+` 和 `-` 的成员函数重载，已经满足题目要求。

示例：

```cpp
ostream& operator<<(ostream& os, const Point& p) {
    // 如果要访问 private 成员，需要设计 getter 或声明为 friend
    return os;
}
```

如果要保持封装，可以先加 getter：

```cpp
int getX() const { return x; }
int getY() const { return y; }
```

然后非成员输出函数通过 getter 访问。

------

# 19. 一分钟速背版

> 实验 5.2 是 `Point` 类运算符重载。我定义了 `Point` 类，坐标 `x` 和 `y` 是 private 成员。为了让 `Point` 对象可以使用 `+` 和 `-`，我把 `operator+` 和 `operator-` 重载为成员函数。
>
> `Point + Point` 表示两个点的坐标分别相加，`Point + int` 表示两个坐标都加同一个整数，减法同理。
>
> 这些运算符函数都声明为 `const`，因为它们只读取对象坐标，不修改原对象。它们返回新的 `Point` 对象，而不是修改当前对象。如果要修改当前对象，更适合重载 `+=` 或 `-=`。
>
> `p1 + p2` 本质上调用 `p1.operator+(p2)`。当前成员函数版本支持 `p1 + 10`，但不支持 `10 + p1`，因为左操作数不是 `Point`。如果要支持 `10 + p1`，需要写非成员运算符重载。
>
> 本题同时体现了函数重载，因为 `operator+` 有 `Point` 参数版本和 `int` 参数版本，`operator-` 也是这样。

------

# 20. 本实验最可能被问的 5 个问题

1. **`p1 + p2` 本质调用什么？**
	调用 `p1.operator+(p2)`，因为 `operator+` 是 `Point` 的成员函数。
2. **为什么 `operator+` 返回新对象？**
	加法不应该修改原对象，结果应该是一个新的 `Point`。
3. **为什么函数后面加 `const`？**
	因为加减和输出只读取坐标，不修改对象状态。
4. **为什么支持 `p1 + 10`，不支持 `10 + p1`？**
	成员函数形式要求左操作数是 `Point`。`p1 + 10` 能转成 `p1.operator+(10)`，但 `10 + p1` 不能。
5. **运算符重载有什么限制？**
	只能重载已有运算符，不能发明新运算符，不能改变优先级、结合性和操作数个数，且至少一个操作数应是自定义类型。

------

# 21. 这份实验在最终课程体系中的位置

这份实验主要对应：

```text
02 C++ 语言基础：
  函数重载、const 参数、基础输入输出

03 类与对象：
  Point 类、private 成员、构造函数、封装

04 程序结构：
  const 成员函数、对象不被修改的语义

05 继承、派生与多态性：
  运算符重载、成员函数形式、友元/非成员形式的扩展
```

你可以在验收中这样衔接：

> 实验 5.1 体现的是虚函数和抽象类，也就是运行时多态；实验 5.2 体现的是运算符重载，让自定义类对象能使用类似内置类型的运算表达式。它展示了 C++ 中另一种形式的多态：同一个运算符 `+` 或 `-`，面对不同参数类型时调用不同的函数实现。