下面做 **第五份源码级验收准备：基础实验 4 `exp-4.cpp`——I/O 流实验：猜密码游戏**。

这份实验和前面几份不同，它不是重点考类、继承或动态内存，而是重点考察 **C++ 输入输出流、字符串处理、随机数、函数封装、循环控制、条件判断、输入合法性检查**。题目要求程序随机生成一个 4 位不重复数字密码，使用 `cin/cout` 与用户交互，对用户输入进行合法性检查，按“位置正确 / 数字正确但位置错误 / 无正确数字”给出反馈，直到猜对并统计次数。

你的 `exp-4.cpp` 已经把这道题拆成了几个清楚的函数：`hasUniqueDigits` 检查重复数字，`isValidGuess` 检查输入合法性，`generatePassword` 生成目标密码，`printFeedback` 输出反馈，`main` 只负责游戏主循环。源码注释也明确写到本实验对应 I/O 流、字符串处理、控制结构、函数重构和随机数生成。

------

# 基础实验 4 源码级验收准备

## 1. 实验定位

文件：

```text
Basic Experiment/exp-4.cpp
```

实验主题：

```text
I/O 流实验：猜密码游戏
```

核心目标不是“能猜数字”，而是证明你掌握：

```text
cin/cout 输入输出
string 字符串处理
while 循环
if/else 条件判断
continue / break 控制流程
函数封装
随机数生成
输入合法性检查
匿名命名空间
```

这份实验和前面几份实验的区别是：

```text
实验 2.1：类与对象、组合、构造析构
实验 2.2：动态内存、深拷贝、赋值运算符
实验 3：继承、派生、构造析构顺序
实验 4：I/O 流、字符串、控制结构、随机数、函数拆分
```

所以验收时不要硬说它主要体现“面向对象封装”，而应诚实说明：

> 这道题主要是 C++ 基础语法和 I/O 流实验，重点在交互流程、字符串输入合法性检查、随机密码生成和函数模块化。

------

# 2. 题目要求与源码实现对照表

| 题目要求                        | 源码实现                                     | 验收说明                                                    |
| ------------------------------- | -------------------------------------------- | ----------------------------------------------------------- |
| 随机生成一个 4 位不重复数字密码 | `generatePassword()`                         | 使用 `random_device`、`mt19937`、`uniform_int_distribution` |
| 每一位数字在 0—9 之间且不重复   | `password.find(digit) == string::npos`       | 生成时避免重复数字                                          |
| 提示用户输入 4 位数字           | `cin >> guess`                               | 使用 C++ 输入流                                             |
| 使用 `cin/cout` 输入输出        | `cout` 提示，`cin` 接收                      | 满足 I/O 流实验要求                                         |
| 检查输入是否合法                | `isValidGuess()`                             | 检查长度、首位、数字字符、重复数字                          |
| 输入不合法则提示并重新输入      | `continue` 回到循环开头                      | 不合法输入不计入猜测次数                                    |
| 完全正确提示“猜对了”            | `correctPosition == 4`                       | 位置和数字都正确                                            |
| 数字存在但位置不同，提示个数    | `wrongPosition`                              | 统计存在但位置错误的数字                                    |
| 完全不匹配，提示“无正确数字”    | `correctPosition == 0 && wrongPosition == 0` | 没有任何数字命中                                            |
| 猜对后恭喜并输出次数            | `guessCount`                                 | 合法猜测才计数                                              |
| 一直循环直到猜对                | `while (true)` + `break`                     | 主循环控制游戏流程                                          |

------

# 3. 程序整体流程

你的 `main()` 可以按这条线讲：

```text
设置 Windows 控制台编码
输出游戏规则
调用 generatePassword() 生成目标密码
初始化 guess 和 guessCount
进入 while(true) 主循环
  读取用户输入 guess
  调用 isValidGuess() 检查是否合法
    不合法：提示并 continue，不计次数
  合法：guessCount++
  调用 printFeedback() 输出提示
  如果 guess == password：
    输出恭喜和猜测次数
    break 退出循环
程序结束前 pauseAtEnd()
```

源码中 `main()` 正是这样组织：先生成密码和初始化计数，然后在 `while(true)` 中读取 `guess`，不合法输入直接 `continue`，合法输入才递增 `guessCount`，再调用 `printFeedback`，猜对后输出次数并 `break`。

验收时可以这样概括：

> 这个程序主流程非常清楚：先生成目标密码，再不断读取用户猜测。每次先做合法性检查，不合法就提示重新输入且不计次数；合法才计入猜测次数并给出反馈；如果完全匹配，就输出恭喜信息和猜测次数，然后退出循环。

------

# 4. 核心代码讲解

## 4.1 匿名命名空间：让辅助函数只在本文件可见

源码结构：

```cpp
namespace {
    bool hasUniqueDigits(...);
    bool isValidGuess(...);
    string generatePassword();
    void printFeedback(...);
    void pauseAtEnd();
}
```

这些函数都是 `exp-4.cpp` 内部使用的辅助函数，不需要被其他文件调用，所以放在匿名命名空间中。第 7 份文档说明，无名命名空间仅在当前文件可见，无法跨文件访问，适合保持代码局部性，也可替代文件中的 `static` 声明。

### 老师可能问：为什么这些函数放在 `namespace {}` 里？

答：

> 这是匿名命名空间。里面的函数只在当前 `.cpp` 文件中可见，不能跨文件访问。`hasUniqueDigits`、`isValidGuess`、`generatePassword`、`printFeedback` 都只是本实验内部辅助函数，不需要暴露给其他文件，所以放在匿名命名空间中可以减少全局命名污染。

------

## 4.2 `hasUniqueDigits`：检查数字是否重复

源码：

```cpp
bool hasUniqueDigits(const string& value) {
    for (size_t i = 0; i < value.size(); ++i) {
        for (size_t j = i + 1; j < value.size(); ++j) {
            if (value[i] == value[j]) {
                return false;
            }
        }
    }
    return true;
}
```

它使用双重循环比较每一对字符：

```text
如果 value[i] == value[j]
说明有重复字符
返回 false
```

如果全部比较完都没有重复，就返回 `true`。

因为密码长度固定为 4，所以这种 O(n²) 检查非常简单，性能完全够用。

### 老师可能问：为什么不用数组或 set 判断重复？

答：

> 可以用数组或 `set`，但本题只有 4 个字符，双重循环更直观，容易说明。它逐个比较任意两个位置是否相同，一旦发现重复就返回 false。

### 老师可能问：为什么参数用 `const string&`？

答：

> 引用避免复制字符串，`const` 保证函数不会修改输入内容。这个函数只是检查字符串是否有重复字符，不应该改变它。

------

## 4.3 `isValidGuess`：用户输入合法性检查

源码逻辑：

```cpp
bool isValidGuess(const string& guess) {
    if (guess.size() != 4) {
        return false;
    }

    if (guess[0] == '0') {
        return false;
    }

    for (size_t i = 0; i < guess.size(); ++i) {
        if (guess[i] < '0' || guess[i] > '9') {
            return false;
        }
    }

    return hasUniqueDigits(guess);
}
```

源码注释中明确列出了 4 个检查条件：

```text
1. 长度必须为 4
2. 首位不能为 0，保证它是四位整数
3. 每个字符都必须是数字
4. 四个数字不能重复
```



这个函数是本实验非常容易被问的核心点。

### 老师可能问：为什么输入用 `string`，不用 `int`？

答：

> 因为题目要求检查每一位数字是否重复、长度是否为 4。如果用 `int`，输入 `123` 和 `0123` 的位数处理会比较麻烦，而且不容易逐位检查。用 `string` 可以直接通过 `size()` 判断长度，通过 `guess[i]` 访问每一位字符，更适合本题。

源码注释里也明确写了：输入用 `string` 而不是 `int`，是为了保留每一位字符并方便判断重复数字。

### 老师可能问：为什么首位不能为 0？

答：

> 当前实现把密码定义为“4 位整数”，所以首位不能为 0。如果允许 `0123`，它更像 4 位字符串密码，而不是四位整数。源码注释也说明了这一点：当前实现要求首位不能为 0，如果允许 `0123`，就应该去掉首位检查。

### 老师可能追问：题目说每一位数字在 0—9 之间，那首位能不能是 0？

答：

> 这里有两种理解。如果强调“4 位整数”，首位不能为 0，因为 `0123` 不是普通意义上的四位整数；如果把它理解为“4 位数字字符串”，首位可以为 0。我的代码选择了“4 位整数”的理解，并在合法性检查中排除了首位 0。若老师要求允许 `0123`，只需要删除 `guess[0] == '0'` 这段检查，并把生成密码第一位的随机范围从 `1—9` 改成 `0—9`。

------

## 4.4 `generatePassword`：生成目标密码

源码逻辑：

```cpp
string generatePassword() {
    const char* fixedPassword = getenv("FIXED_PASSWORD");
    if (fixedPassword != nullptr) {
        string password = fixedPassword;
        if (isValidGuess(password)) {
            return password;
        }
    }

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> firstDigitDist(1, 9);
    uniform_int_distribution<int> otherDigitDist(0, 9);

    string password;
    password += static_cast<char>('0' + firstDigitDist(gen));

    while (password.size() < 4) {
        char digit = static_cast<char>('0' + otherDigitDist(gen));
        if (password.find(digit) == string::npos) {
            password += digit;
        }
    }

    return password;
}
```

这个函数有两个模式。

第一，测试/演示模式：

```cpp
const char* fixedPassword = getenv("FIXED_PASSWORD");
```

如果设置了环境变量 `FIXED_PASSWORD`，并且这个密码合法，就直接使用它。这是为了课堂演示或自动测试时可以固定答案。

第二，正常随机模式：

```cpp
random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> firstDigitDist(1, 9);
uniform_int_distribution<int> otherDigitDist(0, 9);
```

首位从 1—9 中选，后续位从 0—9 中选。每次生成一个字符后，用：

```cpp
password.find(digit) == string::npos
```

判断是否已经出现过。如果没出现，才追加到密码中。源码注释也明确说明普通运行时使用随机数生成首位非 0 且数字不重复的密码。

### 老师可能问：为什么不用 `rand()`？

答：

> `rand()` 是 C 风格随机数接口，随机质量和控制方式较简单。这里使用 C++ `<random>` 中的 `random_device`、`mt19937` 和 `uniform_int_distribution`，能更清楚地表示随机数引擎和随机分布，也更符合现代 C++ 写法。

### 老师可能问：`mt19937` 是什么？

答：

> `mt19937` 是 C++ 标准库提供的一种伪随机数生成器。这里用 `random_device` 生成种子，再用 `mt19937` 生成随机数。

### 老师可能问：`string::npos` 是什么？

答：

> `string::npos` 表示 `find` 没有找到目标字符。这里 `password.find(digit) == string::npos` 表示当前密码中还没有这个数字，所以可以加入，保证数字不重复。

------

## 4.5 `printFeedback`：根据用户猜测输出提示

源码核心逻辑：

```cpp
void printFeedback(const string& password, const string& guess) {
    int correctPosition = 0;
    int wrongPosition = 0;

    for (size_t i = 0; i < guess.size(); ++i) {
        if (guess[i] == password[i]) {
            ++correctPosition;
        } else if (password.find(guess[i]) != string::npos) {
            ++wrongPosition;
        }
    }

    ...
}
```

其中：

```text
correctPosition：数字正确且位置正确
wrongPosition：数字存在但位置错误
```

源码注释也明确写了这两个变量的含义。

判断流程是：

```text
如果 guess[i] == password[i]
  数字和位置都正确，correctPosition++

否则如果 password.find(guess[i]) != string::npos
  说明这个数字在密码中存在，但位置不同，wrongPosition++
```

然后根据统计结果输出：

```text
correctPosition == 4
  猜对了

correctPosition == 0 && wrongPosition == 0
  无正确数字

correctPosition == 0
  有 X 个数字正确但位置错误

其他情况
  有 X 个数字正确且位置正确，若 wrongPosition > 0 再输出位置错误数字个数
```

### 老师可能问：为什么先判断位置正确，再判断数字存在？

答：

> 因为位置正确的数字本身也一定存在。如果先用 `find` 判断存在，可能把位置正确的数字也算到“位置错误”里。正确逻辑应该是先判断 `guess[i] == password[i]`，否则再判断这个数字是否存在于密码中。

### 老师可能问：为什么 `guess` 里不会有重复数字？

答：

> 因为进入 `printFeedback` 之前，`main` 已经调用 `isValidGuess()` 做合法性检查，只有长度为 4、全是数字、首位非 0、且不重复的输入才会进入反馈函数。不合法输入会直接 `continue`，不会计数也不会反馈。

------

## 4.6 `main`：游戏主循环

源码关键部分：

```cpp
while (true) {
    cout << "\n请输入你猜测的 4 位整数密码：";
    cin >> guess;

    if (!isValidGuess(guess)) {
        cout << "输入不合法。请输入首位非 0、且 4 个数字互不重复的 4 位整数。" << endl;
        continue;
    }

    ++guessCount;
    printFeedback(password, guess);

    if (guess == password) {
        cout << "恭喜你，成功猜出密码！" << endl;
        cout << "你一共猜了 " << guessCount << " 次。" << endl;
        break;
    }
}
```

这里的控制结构非常适合验收追问：

```text
while(true)：持续猜测
continue：输入不合法，跳过本轮，重新输入
++guessCount：只有合法输入才计入次数
break：猜对后退出循环
```

源码注释也说明：主循环直到用户猜对才 `break`，每轮先做合法性检查，不合法不计入猜测次数。

### 老师可能问：为什么用 `while(true)`？

答：

> 因为用户猜测次数不确定，程序需要一直运行到用户猜对为止。`while(true)` 配合猜对后的 `break` 可以清楚表达“无限循环直到满足退出条件”。

### 老师可能问：为什么不合法输入不计次数？

答：

> 因为不合法输入不是真正的一次有效猜测。程序先调用 `isValidGuess()` 检查，如果不合法就 `continue`，不会执行 `++guessCount`，所以不会计入次数。

### 老师可能问：`continue` 和 `break` 在这里分别做什么？

答：

> `continue` 用于输入不合法时跳过本轮后续逻辑，回到循环开头重新输入。`break` 用于用户猜对后直接退出循环，结束游戏。

------

# 5. 函数职责拆分

你的代码把功能拆成了这些函数：

| 函数               | 职责                     | 是否修改游戏状态 |
| ------------------ | ------------------------ | ---------------- |
| `hasUniqueDigits`  | 检查字符串是否有重复字符 | 不修改           |
| `isValidGuess`     | 判断用户输入是否合法     | 不修改           |
| `generatePassword` | 生成目标密码             | 返回新密码       |
| `printFeedback`    | 根据密码和猜测输出反馈   | 不修改密码和猜测 |
| `pauseAtEnd`       | 结束前暂停               | 不影响核心逻辑   |
| `main`             | 组织游戏流程             | 控制循环和计数   |

验收时可以这样说：

> 我没有把所有逻辑都堆在 `main` 中，而是把“生成密码、检查合法性、输出反馈”等独立功能封装成函数。这样 `main` 只负责游戏流程，函数职责更清楚，也方便单独测试。

这也对应第 2 份文档中“函数用于模块化设计”的知识点。

------

# 6. 为什么本题没有使用类

这点老师可能问，尤其课程叫“面向对象”。

### 老师可能问：这道题为什么没有定义类？

答：

> 这道题是 I/O 流实验，题目重点是 `cin/cout`、字符串处理、随机数和控制结构，不是类与对象实验。当前程序规模较小，用函数拆分已经能清楚表达逻辑。如果要扩展为更完整的 OOP 设计，可以定义 `PasswordGame` 类，把 `password`、`guessCount` 作为成员变量，把 `generatePassword`、`isValidGuess`、`printFeedback`、`run` 作为成员函数。但按本实验要求，函数式模块化已经足够。

可以补充一个改进方向：

```cpp
class PasswordGame {
private:
    string password;
    int guessCount;

public:
    void run();
};
```

但不要说当前代码“不好”，而是说：

> 当前符合 I/O 流基础实验目标；类封装可作为扩展设计。

------

# 7. 关于“4 位整数”和“允许 0”的边界解释

题目文字里同时出现：

```text
每一位数字在 0—9 之间
4 位数字（需为整数）
```

你的代码选择：

```text
首位不能为 0
```

源码注释明确说明当前实现要求首位不能为 0，因此密码是“4 位整数”；如果允许 `0123`，应去掉首位检查。

验收时建议这样讲：

> 我把题目中的“4 位整数”理解为普通四位数，所以第一位不能为 0。如果把题目理解为“长度为 4 的数字串”，那可以允许第一位为 0。我的代码里这个规则集中在 `isValidGuess` 和 `generatePassword`，如果要调整，只需要改这两个地方。

这会显得你对需求边界很清楚。

------

# 8. 知识点映射表

| 课程章节    | 知识点       | 源码体现                                               | 验收讲法                            |
| ----------- | ------------ | ------------------------------------------------------ | ----------------------------------- |
| 02 C++ 基础 | `cin/cout`   | `cin >> guess`、`cout << ...`                          | 使用 C++ I/O 流完成交互             |
| 02 C++ 基础 | `string`     | `string password`、`string guess`                      | 方便检查长度和每一位字符            |
| 02 C++ 基础 | 控制结构     | `while(true)`、`if/else`、`continue`、`break`          | 持续猜测、非法输入重来、猜对退出    |
| 02 C++ 基础 | 函数封装     | `isValidGuess`、`generatePassword`、`printFeedback`    | 主函数只保留主流程                  |
| 02 C++ 基础 | 字符判断     | `guess[i] < '0'                                        |                                     |
| 07 命名空间 | 匿名命名空间 | `namespace { ... }`                                    | 内部辅助函数只在当前文件可见        |
| 标准库      | 随机数       | `random_device`、`mt19937`、`uniform_int_distribution` | 使用现代 C++ 随机数生成密码         |
| 工程实践    | 可测试性     | `FIXED_PASSWORD` 环境变量                              | 便于自动测试和现场演示              |
| 工程实践    | 平台相关     | `windows.h`、`SetConsoleOutputCP`、`system("pause")`   | 服务于 Windows 控制台中文显示和暂停 |

------

# 9. 现场演示建议

## 9.1 编译方式

Windows MinGW：

```bash
g++ -std=c++17 -Wall -Wextra -pedantic exp-4.cpp -o exp-4.exe
```

运行：

```bash
.\exp-4.exe
```

源码包含：

```cpp
#include <windows.h>
SetConsoleOutputCP(CP_UTF8);
SetConsoleCP(CP_UTF8);
system("pause");
```

所以它更适合 Windows 控制台环境。跨平台时需要移除 Windows 相关代码。

------

## 9.2 使用固定密码演示

为了验收现场更可控，建议使用源码支持的环境变量 `FIXED_PASSWORD`。例如设置固定密码为 `1234`。

Windows CMD：

```bash
set FIXED_PASSWORD=1234
exp-4.exe
```

PowerShell：

```powershell
$env:FIXED_PASSWORD=1234
.\exp-4.exe
```

同时如果不想最后暂停：

CMD：

```bash
set NO_PAUSE=1
```

PowerShell：

```powershell
$env:NO_PAUSE=1
```

验收时可以说：

> 正常运行时密码随机生成；为了课堂演示或自动测试，我提供了 `FIXED_PASSWORD` 环境变量。如果它存在且合法，就使用固定密码，这样可以稳定演示各种反馈情况。

------

## 9.3 推荐演示输入

固定密码：

```text
1234
```

演示流程：

| 输入   | 预期说明                                       |
| ------ | ---------------------------------------------- |
| `1123` | 不合法，数字重复                               |
| `0123` | 不合法，首位为 0                               |
| `abcd` | 不合法，包含非数字                             |
| `5678` | 无正确数字                                     |
| `2143` | 4 个数字都正确但位置错误                       |
| `1243` | 2 个数字正确且位置正确，2 个数字正确但位置错误 |
| `1234` | 猜对，输出猜测次数                             |

注意：不合法输入不会计入次数；合法输入才计数。

------

# 10. 现场讲解稿

你可以按下面这段直接讲：

> 这个实验是 I/O 流实验，核心是用 `cin/cout` 完成猜密码游戏的交互。我用 `string` 保存用户输入，而不是 `int`，因为本题需要判断长度、逐位判断是否是数字、以及检查每一位是否重复。
>
> 程序启动后调用 `generatePassword()` 生成一个首位非 0、四位数字互不重复的密码。正常情况下使用 `<random>` 中的 `random_device`、`mt19937` 和 `uniform_int_distribution` 生成随机数；为了验收演示，也支持通过 `FIXED_PASSWORD` 环境变量固定答案。
>
> 用户每次输入后，先调用 `isValidGuess()` 检查是否合法。长度不是 4、首位为 0、含非数字字符或数字重复都会判为非法，非法输入直接 `continue`，不计入猜测次数。
>
> 合法输入才调用 `printFeedback()` 输出反馈。它统计两个值：`correctPosition` 表示数字和位置都正确，`wrongPosition` 表示数字存在但位置错误。如果 4 个位置都正确，就输出猜对并退出循环。
>
> 我把重复数字检查、合法性检查、密码生成、反馈输出分别封装成函数，`main` 只负责组织游戏流程，所以代码结构比较清楚。

------

# 11. 老师高频追问与标准回答

## 问题 1：这道题主要考察什么？

答：

> 主要考察 C++ I/O 流、字符串处理、随机数、循环控制、条件判断和函数封装。它不是主要考类和继承，而是基础语法和交互程序设计实验。

------

## 问题 2：为什么输入用 `string`，不用 `int`？

答：

> 因为我要检查输入长度是否为 4、每一位是否是数字、数字是否重复。用 `string` 可以通过 `size()` 判断长度，通过下标访问每一位字符，更适合本题。如果用 `int`，像前导 0 和逐位检查会更麻烦。

------

## 问题 3：为什么首位不能为 0？

答：

> 我把题目中的“4 位整数”理解为普通四位数，所以首位不能为 0。如果允许 `0123`，那更像“4 位数字字符串”。当前代码注释也说明，如果允许 `0123`，可以去掉首位检查，并修改生成密码时第一位的随机范围。

------

## 问题 4：`isValidGuess` 检查了哪些条件？

答：

> 它检查四点：长度必须是 4；首位不能是 0；每个字符必须是 `'0'` 到 `'9'` 之间；四个数字不能重复。

------

## 问题 5：为什么不合法输入不计入猜测次数？

答：

> 因为不合法输入不算一次有效猜测。代码中先调用 `isValidGuess()`，如果不合法就 `continue` 回到循环开头，不会执行 `++guessCount`。

------

## 问题 6：`continue` 在这里有什么作用？

答：

> 当输入不合法时，`continue` 跳过本轮后续的计数和反馈逻辑，直接进入下一轮输入。

------

## 问题 7：`break` 在这里有什么作用？

答：

> 当用户输入与密码完全一致时，程序输出恭喜和猜测次数，然后用 `break` 跳出 `while(true)` 循环，结束游戏。

------

## 问题 8：为什么用 `while(true)`？

答：

> 因为用户需要猜多少次是不确定的，程序应一直运行直到猜对。用 `while(true)` 表示持续循环，再用猜对后的 `break` 控制退出。

------

## 问题 9：密码是怎么生成的？

答：

> 正常情况下，程序使用 `random_device` 生成随机种子，使用 `mt19937` 作为随机数引擎。第一位从 1 到 9 中随机生成，后面几位从 0 到 9 中生成，并用 `password.find(digit) == string::npos` 保证不重复。

------

## 问题 10：为什么第一位随机范围是 1 到 9？

答：

> 因为当前实现要求密码是 4 位整数，首位不能为 0，所以第一位从 1 到 9 生成。

------

## 问题 11：`password.find(digit) == string::npos` 是什么意思？

答：

> `find` 用来查找某个字符是否已经出现在字符串中，`string::npos` 表示没有找到。这里表示当前数字还没有出现在密码中，所以可以加入密码。

------

## 问题 12：`printFeedback` 怎么判断“位置正确”和“位置错误”？

答：

> 它逐位比较 `guess[i]` 和 `password[i]`。如果相等，说明数字和位置都正确，`correctPosition++`；否则如果这个数字能在密码中找到，说明数字存在但位置错误，`wrongPosition++`。

------

## 问题 13：为什么要先判断 `guess[i] == password[i]`？

答：

> 因为位置正确的数字也一定存在。如果先判断数字存在，可能把位置正确的情况误算成位置错误。所以先判断位置完全正确，再判断数字存在但位置不对。

------

## 问题 14：如果有重复输入，会不会影响反馈统计？

答：

> 不会，因为重复输入在 `isValidGuess()` 阶段就被判为非法，不会进入 `printFeedback()`。因此反馈函数默认处理的是合法猜测。

------

## 问题 15：为什么有 `FIXED_PASSWORD`？

答：

> 这是为了演示和自动测试。正常运行时密码随机生成，但如果设置了 `FIXED_PASSWORD` 且它合法，程序会使用固定密码，这样验收时可以稳定演示不同反馈结果。

------

## 问题 16：这个程序有没有体现面向对象？

答：

> 这道题是 I/O 流基础实验，主要体现输入输出、字符串、随机数和控制结构。它没有定义类，所以不是主要体现面向对象的题目。如果扩展，可以把密码和猜测次数封装到 `PasswordGame` 类中，但按本实验要求，函数模块化已经满足目标。

------

## 问题 17：为什么这些辅助函数放进匿名命名空间？

答：

> 因为这些函数只在当前源文件中使用，不需要暴露给其他文件。匿名命名空间可以让它们只在本文件可见，避免全局命名冲突。

------

## 问题 18：`cin >> guess` 能处理空格吗？

答：

> `cin >> guess` 会读取一个以空白分隔的字符串。如果用户输入空格，它会按多个输入片段处理。对本题来说，用户应输入连续 4 位数字，所以这种读取方式足够。

------

## 问题 19：这份代码有什么平台相关问题？

答：

> 代码使用了 `windows.h`、`SetConsoleOutputCP`、`SetConsoleCP` 和 `system("pause")`，主要是为了 Windows 控制台中文显示和暂停。如果在 Linux 或 macOS 编译，需要去掉或替换这些 Windows 专属代码。

------

## 问题 20：如果老师要求允许 `0123`，代码怎么改？

答：

> 删除 `isValidGuess()` 中首位不能为 0 的判断，也就是去掉 `if (guess[0] == '0') return false;`；然后把 `generatePassword()` 中第一位随机分布从 `uniform_int_distribution<int> firstDigitDist(1, 9)` 改成 `0, 9`。同时规则提示也要改成“4 位数字字符串”。

------

# 12. 验收风险点与修正建议

| 风险点                    | 当前源码情况                                              | 验收时怎么说                                              | 是否必须改                     |
| ------------------------- | --------------------------------------------------------- | --------------------------------------------------------- | ------------------------------ |
| 首位不允许 0              | 当前实现要求首位非 0                                      | 这是按“4 位整数”理解；若按数字串理解，可放开              | 不必改，但要能解释             |
| Windows 依赖              | 使用 `windows.h`、`SetConsoleOutputCP`、`system("pause")` | 为 Windows 控制台中文显示和暂停服务                       | Windows 验收不必改；跨平台需改 |
| 没有使用类                | 当前是函数式模块化                                        | 本题是 I/O 流实验，不是类实验；可扩展为 `PasswordGame` 类 | 不必改                         |
| `<ctime>` 头文件          | 源码包含但当前逻辑没有使用 `time()`                       | 可以删除，不影响程序                                      | 可选优化                       |
| `<algorithm>` 头文件      | 当前没有明显使用算法库函数                                | 可以删除，不影响程序                                      | 可选优化                       |
| 随机答案不便演示          | 使用随机生成                                              | 已提供 `FIXED_PASSWORD` 环境变量固定答案                  | 已处理                         |
| `cin >> guess` 不处理整行 | 读取无空格 token                                          | 本题要求 4 位连续数字，足够                               | 不必改                         |
| 没有异常处理              | 输入非法通过返回值处理                                    | 本题普通输入校验用返回值更自然，不必抛异常                | 不必改                         |

------

# 13. 可选优化说明

如果老师问“还能怎么改进”，可以答：

> 可以把游戏封装成 `PasswordGame` 类，把 `password` 和 `guessCount` 做成成员变量，把生成密码、检查输入、反馈输出、运行循环做成成员函数。也可以把首位是否允许 0 做成配置项。跨平台方面，可以去掉 `windows.h` 和 `system("pause")`。另外，当前包含的 `<ctime>` 和 `<algorithm>` 不是核心必需头文件，可以精简。

示意扩展：

```cpp
class PasswordGame {
private:
    string password;
    int guessCount;

public:
    void run();
};
```

答辩时注意说：

> 这是扩展方向，不是当前实验必须要求。

------

# 14. 一分钟速背版

> 实验 4 是 I/O 流实验，主题是猜密码游戏。程序使用 `cin/cout` 完成交互，用 `string` 保存输入，因为需要检查长度、逐位判断数字和检查重复。
>
> 程序通过 `generatePassword()` 生成首位非 0、四位数字互不重复的密码；为了方便验收演示，也支持 `FIXED_PASSWORD` 环境变量固定密码。
>
> 用户输入后，先调用 `isValidGuess()` 检查是否合法：长度为 4、首位非 0、全是数字、没有重复。非法输入直接 `continue`，不计入猜测次数。
>
> 合法输入调用 `printFeedback()`，统计 `correctPosition` 和 `wrongPosition`。前者表示数字和位置都正确，后者表示数字存在但位置错误。完全正确时输出“猜对了”，打印猜测次数并 `break` 退出循环。
>
> 这道题重点体现 I/O 流、字符串处理、随机数、循环控制、条件判断和函数模块化，不是主要体现继承或多态。

------

# 15. 本实验最可能被问的 5 个问题

1. **为什么用 `string` 而不是 `int`？**
	因为需要检查长度、逐位判断是否为数字、判断是否重复。`string` 更适合逐字符处理。
2. **为什么首位不能为 0？**
	因为当前按“4 位整数”理解题目。若按“4 位数字串”理解，可以允许 0 开头，代码也容易修改。
3. **如何保证密码数字不重复？**
	生成时用 `password.find(digit) == string::npos` 判断新数字未出现；输入时用 `hasUniqueDigits()` 检查用户输入无重复。
4. **`correctPosition` 和 `wrongPosition` 分别表示什么？**
	`correctPosition` 表示数字和位置都正确；`wrongPosition` 表示数字存在但位置错误。
5. **不合法输入为什么不计次数？**
	因为不合法输入不是有效猜测，代码在 `++guessCount` 前做合法性检查，不合法直接 `continue`。

------

# 16. 这份实验在最终课程体系中的位置

这份实验主要对应：

```text
02 C++ 语言基础：
  string、cin/cout、函数、if/else、while、continue、break

07 命名空间：
  匿名命名空间限制辅助函数作用域

工程实践：
  随机数、输入合法性检查、函数职责拆分、演示用环境变量
```

你可以在验收中这样衔接：

> 前面实验 2.1 和 2.2 重点是类与对象、动态内存和资源管理；实验 3 重点是继承和派生；实验 4 回到交互程序设计，重点展示 C++ I/O 流、字符串处理、控制结构和函数模块化。下一份实验 5.1 会在交通工具体系上进一步比较非虚函数、虚函数和抽象类。