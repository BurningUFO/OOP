#include <algorithm>
#include <chrono>
#include <clocale>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-4.cpp" -o "exp-4.exe"
 * 运行:
 *   .\exp-4.exe
 */

using namespace std;

/*
 * 基础实验 4：猜密码游戏
 *
 * 课程知识点对应：
 * 1. I/O 流：使用 cin/cout 完成交互，而不是 C 风格 scanf/printf。
 * 2. 字符串处理：把用户输入作为 string 检查长度、数字字符和重复数字。
 * 3. 控制结构：while 循环持续猜测，if/else 按匹配情况输出提示。
 * 4. 函数重构：密码生成、合法性检查、反馈输出分别封装，主函数只保留游戏流程。
 * 5. 随机数：使用 random_device、mt19937 和 uniform_int_distribution 生成不重复数字。
 *
 * 6739
 * - 输入用 string 而不是 int，是为了保留每一位字符并方便判断重复数字。
 * - 当前实现要求首位不能为 0，因此密码是“4 位整数”；如果允许 0123，则应去掉首位检查。
 */

namespace {
// 判断字符串中是否没有重复字符。这里用于检查 4 位数字互不重复。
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

// 用户输入合法性：
// 1. 长度必须为 4；
// 2. 首位不能为 0，保证它是四位整数；
// 3. 每个字符都必须是数字；
// 4. 四个数字不能重复。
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

// 生成目标密码。FIXED_PASSWORD 是为了自动测试或课堂演示时固定答案；
// 普通运行时使用随机数生成一个首位非 0 且数字不重复的密码。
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

    //把上面两行注释掉，
    // 再取消注释下面这一句，改用当前时间作为随机种子。
    // mt19937 gen(static_cast<unsigned int>(chrono::steady_clock::now().time_since_epoch().count()));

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

// 根据用户猜测给出提示：
// correctPosition 变量表示数字和位置都正确；
// wrongPosition 变量表示数字存在但位置错误。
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

    if (correctPosition == 4) {
        cout << "猜对了！" << endl;
        return;
    }

    if (correctPosition == 0 && wrongPosition == 0) {
        cout << "无正确数字。" << endl;
        return;
    }

    if (correctPosition == 0) {
        cout << "有 " << wrongPosition << " 个数字正确但位置错误。" << endl;
        return;
    }

    cout << "有 " << correctPosition << " 个数字正确且位置正确";
    if (wrongPosition > 0) {
        cout << "，有 " << wrongPosition << " 个数字正确但位置错误";
    }
    cout << "。" << endl;
}

// 保留暂停，方便 Windows 控制台下看清结果；设置 NO_PAUSE 时跳过。
void pauseAtEnd() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");

    cout << "========== 实验 4：猜密码游戏 ==========" << endl;
    cout << "规则：密码为 4 位整数，首位不为 0，且 4 个数字互不重复。" << endl;

    string password = generatePassword();
    string guess;
    int guessCount = 0;

    // 主循环直到用户猜对才 break。每轮先做合法性检查，不合法不计入猜测次数。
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

    pauseAtEnd();
    return 0;
}
