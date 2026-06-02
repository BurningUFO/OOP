#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <clocale>
#include <limits>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-2.1.cpp" -o "exp-2.1.exe"
 * 运行:
 *   .\exp-2.1.exe
 */

using namespace std;

/*
 * 基础实验 2.1：Point 与 Triangle 类
 *
 * 课程知识点对应：
 * 1. 类与对象：Point 抽象二维点，Triangle 组合三个 Point 对象。
 * 2. 封装：坐标 x、y 和三角形顶点都设为 private，外部只能通过成员函数访问和修改。
 * 3. 构造函数/析构函数：构造和析构中输出对象地址，便于观察对象生命周期。
 * 4. 类的组合：Triangle 的成员 p1、p2、p3 是 Point 对象，不是继承关系，而是“has-a”组合关系。
 * 5. const 成员函数：distanceTo、getArea、getPerimeter 不修改对象状态，因此声明为 const。
 *
 * - 创建 Triangle 时，先构造它的三个 Point 成员，再执行 Triangle 构造函数体。
 * - 析构顺序与构造相反：先执行 Triangle 析构函数体，再析构成员 Point。
 * - 判断全等时使用三边排序后逐一比较，这是 SSS 判定。
 */

namespace {
// 观察构造/析构顺序时需要暂停；自动测试或快速演示时可设置 NO_PAUSE 跳过暂停。
void pauseForObservation() {
    if (getenv("NO_PAUSE") != nullptr) {
        return;
    }
    system("pause");
}
}

class Point {
private:
    // 坐标作为 private 成员，体现数据隐藏，避免外部随意破坏点对象状态。
    double x;
    double y;

public:
    // 默认参数满足题目要求：用户不输入坐标时默认初始化为 (1,1)。
    // 初始化列表比在函数体内赋值更直接，也能保证成员创建时即有合法初值。
    Point(double x_val = 1.0, double y_val = 1.0) : x(x_val), y(y_val) {
        cout << "  -> [构造 Point] 对象地址: " << this
             << "，坐标: (" << x << ", " << y << ")" << endl;
        pauseForObservation();
    }

    // 拷贝构造函数用于观察对象复制。当前程序主要按引用传递 Triangle，
    // 因此正常业务中不会频繁复制 Point，这也体现 const 引用能减少拷贝。
    Point(const Point& other) : x(other.x), y(other.y) {
        cout << "  -> [拷贝构造 Point] 新对象地址: " << this
             << "，来源对象地址: " << &other
             << "，坐标: (" << x << ", " << y << ")" << endl;
        pauseForObservation();
    }

    // 析构函数在对象生命周期结束时自动调用，本例通过输出地址观察调用顺序。
    ~Point() {
        cout << "  -> [析构 Point] 对象地址: " << this
             << "，坐标: (" << x << ", " << y << ")" << endl;
        pauseForObservation();
    }

    // 输入函数直接修改当前 Point 的坐标，是对象行为的一部分。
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

    // const 表示该函数只读取两个点的坐标，不修改当前对象。
    double distanceTo(const Point& p) const {
        return sqrt((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y));
    }
};

class Triangle {
private:
    // Triangle 由三个 Point 组合而成，这是“整体-部分”关系，不适合用继承。
    Point p1;
    Point p2;
    Point p3;
    int id;

public:
    // 创建 Triangle 时，成员 p1/p2/p3 会先按默认构造函数初始化为 (1,1)，
    // 然后才执行 Triangle 构造函数体。这是组合类构造顺序的重点。
    explicit Triangle(int triangle_id) : p1(), p2(), p3(), id(triangle_id) {
        cout << "=> [构造 Triangle] 三角形 " << id
             << " 构造完成，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 析构时先执行 Triangle 的析构函数体，再按成员声明的逆序析构 p3、p2、p1。
    ~Triangle() {
        cout << "=> [析构 Triangle] 三角形 " << id
             << " 开始析构，对象地址: " << this << endl;
        pauseForObservation();
    }

    // 输入顶点后用面积判断三点是否共线，避免退化三角形进入后续计算。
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

    // 使用引用参数一次性返回三条边，避免定义额外结构体，也体现引用传参。
    void getSides(double& a, double& b, double& c) const {
        a = p1.distanceTo(p2);
        b = p2.distanceTo(p3);
        c = p3.distanceTo(p1);
    }

    // 周长由三边求和得到。该函数不修改三角形，所以是 const 成员函数。
    double getPerimeter() const {
        double a, b, c;
        getSides(a, b, c);
        return a + b + c;
    }

    // 使用海伦公式计算面积：sqrt(p(p-a)(p-b)(p-c))。
    // 浮点运算可能产生极小负数，所以对 -1e-8 到 0 的误差做修正。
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
};

// 全等判断不应修改三角形，所以参数使用 const 引用：
// 既避免按值传递产生对象拷贝，也保证函数不会修改实参。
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

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");
    cout << fixed << setprecision(2);

    cout << "========== 实验 2.1：三角形 ==========" << endl;
    cout << "说明：Triangle 的三个顶点会先按默认值 (1,1) 构造，再由输入函数赋予新坐标。" << endl;
    cout << "请根据暂停信息观察 Point 与 Triangle 的构造、析构顺序。" << endl;

    {
        Triangle t1(1);
        Triangle t2(2);

        t1.inputVertices();
        t2.inputVertices();

        cout << "\n三角形 1 的周长: " << t1.getPerimeter()
             << "，面积: " << t1.getArea() << endl;
        cout << "三角形 2 的周长: " << t2.getPerimeter()
             << "，面积: " << t2.getArea() << endl;

        if (areCongruent(t1, t2)) {
            cout << "判断结果：这两个三角形全等。" << endl;
        } else {
            cout << "判断结果：这两个三角形不全等。" << endl;
        }

        cout << "\n即将离开作用域，观察析构顺序。" << endl;
        pauseForObservation();
    }
    pauseForObservation();
    cout << "\n========== 实验结束 ==========" << endl;
    return 0;
}
