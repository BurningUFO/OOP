#include <clocale>
#include <cstdlib>
#include <iostream>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-5.2.cpp" -o "exp-5.2.exe"
 * 运行:
 *   .\exp-5.2.exe
 */

using namespace std;

/*
 * 基础实验 5.2：Point 类运算符重载
 *
 * 课程知识点对应：
 * 1. 运算符重载：把 + 和 - 定义成 Point 的成员函数，使自定义对象能像内置类型一样运算。
 * 2. 函数重载：operator+ 有 Point 参数版本和 int 参数版本，operator- 同理。
 * 3. const 成员函数：加减运算和输出都不修改原对象，因此加 const。
 * 4. 返回值对象：运算结果返回新的 Point，不改变参与运算的原始点。
 *
 *
 * - p1 + p2 本质上会调用 p1.operator+(p2)。
 * - 成员函数版本支持点对象加整数；如果要支持整数加点对象，还需要再写非成员重载。
 */

class Point {
private:
    // 坐标设为 private，体现封装；外部通过构造函数和 print 观察对象。
    int x;
    int y;

public:
    // 默认参数使 Point 可以默认构造为 (0,0)，也可以传入具体坐标。
    Point(int x_value = 0, int y_value = 0) : x(x_value), y(y_value) {}

    // 两个 Point 相加：对应 (x1 + x2, y1 + y2)。
    // 返回新对象，不修改当前对象和 other。
    Point operator+(const Point& other) const {
        return Point(x + other.x, y + other.y);
    }

    // Point 加整数：两个坐标都加同一个整数。
    Point operator+(int value) const {
        return Point(x + value, y + value);
    }

    // 两个 Point 相减：对应 (x1 - x2, y1 - y2)。
    Point operator-(const Point& other) const {
        return Point(x - other.x, y - other.y);
    }

    // Point 减整数：两个坐标都减同一个整数。
    Point operator-(int value) const {
        return Point(x - value, y - value);
    }

    // 只输出对象状态，不修改对象，所以声明为 const。
    void print(const string& name) const {
        cout << name << " = (" << x << ", " << y << ")" << endl;
    }
};

void pauseAtEnd() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");

    cout << "========== 实验 5.2：Point 类运算符重载 ==========" << endl;

    Point p1(2, 3);
    Point p2(5, 7);
    Point p3(-1, 4);

    /*
    // 如果要从键盘输入 p1、p2、p3 的坐标，
    // 就把上面三行 Point p1/p2/p3 注释掉，再取消注释这一段。
    int x1, y1;
    int x2, y2;
    int x3, y3;

    cout << "\n请输入 p1 的坐标 x y：";
    cin >> x1 >> y1;
    cout << "请输入 p2 的坐标 x y：";
    cin >> x2 >> y2;
    cout << "请输入 p3 的坐标 x y：";
    cin >> x3 >> y3;

    Point p1(x1, y1);
    Point p2(x2, y2);
    Point p3(x3, y3);
    */

    Point result1 = p1 + p2;
    Point result2 = p2 - p1;
    Point result3 = p1 + 10;
    Point result4 = p2 - 3;
    Point result5 = p1 + p3;
    Point result6 = p3 - 2;

    cout << "\n【原始点对象】" << endl;
    p1.print("p1");
    p2.print("p2");
    p3.print("p3");

    cout << "\n【Point 与 Point 运算】" << endl;
    result1.print("p1 + p2");
    result2.print("p2 - p1");
    result5.print("p1 + p3");

    cout << "\n【Point 与整数运算】" << endl;
    result3.print("p1 + 10");
    result4.print("p2 - 3");
    result6.print("p3 - 2");

    cout << "\n========== 实验结束 ==========" << endl;
    pauseAtEnd();
    return 0;
}
