#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-2.2.cpp" -o "exp-2.2.exe"
 * 运行:
 *   .\exp-2.2.exe
 */

using namespace std;

/*
 * 基础实验 2.2：一维 Vector 类
 *
 * 课程知识点对应：
 * 1. 类与对象：Vector 把“维度 size”和“元素数组 data”封装成一个整体。
 * 2. 动态内存：元素个数运行时确定，因此使用 new[] 动态申请数组。
 * 3. 析构函数：对象销毁时 delete[] data，防止内存泄漏。
 * 4. 深拷贝：类中有指针成员，必须自定义拷贝构造函数和赋值运算符，否则默认浅拷贝会导致重复释放。
 * 5. 自赋值处理：operator= 中先判断 this == &other，避免自己释放自己的数据后再复制。
 * 6. 异常处理：维度非法、维度不匹配时抛出 invalid_argument，由 main 中 catch 统一处理。
 *
 * 线下验收可说明：
 * - 这是典型的“资源管理类”，data 的所有权属于 Vector 对象。
 * - 拷贝构造和赋值运算符都要重新申请空间并复制元素，这叫深拷贝。
 */

class Vector {
private:
    // size 表示向量维度；data 指向堆区动态数组。
    int size;
    int* data;

public:
    // explicit 防止 int 隐式转换成 Vector，例如 Vector v = 8 这种不清晰写法。
    explicit Vector(int dimension = 0) : size(dimension), data(nullptr) {
        if (size < 0) {
            throw invalid_argument("向量维度不能为负数。");
        }

        if (size > 0) {
            // new[] 在堆上申请 size 个 int，生命周期不受函数作用域限制。
            data = new int[size];
            for (int i = 0; i < size; ++i) {
                data[i] = 0;
            }
        }

        cout << "[构造函数] 创建维度为 " << size << " 的向量，对象地址: " << this << endl;
    }

    // 拷贝构造：用已有对象创建新对象时调用。
    // 关键点是不能直接 data = other.data，否则两个对象会指向同一块内存(深拷贝)。
    Vector(const Vector& other) : size(other.size), data(nullptr) {
        if (size > 0) {
            data = new int[size];
            for (int i = 0; i < size; ++i) {
                data[i] = other.data[i];
            }
        }

        cout << "[拷贝构造] 从对象 " << &other << " 复制到新对象 " << this << endl;
    }

    // 析构函数：释放当前对象拥有的动态数组。
    // delete[] 可以安全处理 nullptr，因此不需要额外判断。
    ~Vector() {
        delete[] data;
        cout << "[析构函数] 释放向量对象 " << this << endl;
    }

    // 赋值运算符：对象已经存在，再把另一个对象的内容赋给它时调用。
    // 返回 Vector& 是为了支持连续赋值，例如 a = b = c。
    Vector& operator=(const Vector& other) {
        if (this == &other) {
            cout << "[赋值运算符] 检测到自赋值，对象地址: " << this << endl;
            return *this;
        }

        // 先申请并复制新空间，成功后再释放旧空间；
        // 这样如果 new 失败，原对象仍保持旧状态，比先删旧数据更稳妥。
        int* new_data = nullptr;
        if (other.size > 0) {
            new_data = new int[other.size];
            for (int i = 0; i < other.size; ++i) {
                new_data[i] = other.data[i];
            }
        }

        delete[] data;
        data = new_data;
        size = other.size;

        cout << "[赋值运算符] 将对象 " << &other << " 赋值给对象 " << this << endl;
        return *this;
    }

    // 输入函数负责读入元素，不返回新对象，而是修改当前向量内容。
    void input(const string& vector_name) {
        cout << "请输入 " << vector_name << " 的 " << size << " 个整数元素：" << endl;
        for (int i = 0; i < size; ++i) {
            while (true) {
                cout << vector_name << "[" << i << "] = ";
                if (cin >> data[i]) {
                    break;
                }

                cout << "输入无效，请输入整数。" << endl;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
    }

    // 输出函数不改变向量内容，因此声明为 const。
    void print(const string& vector_name) const {
        cout << vector_name << " = [";
        for (int i = 0; i < size; ++i) {
            cout << data[i];
            if (i != size - 1) {
                cout << ", ";
            }
        }
        cout << "]" << endl;
    }

    // 向量相加要求维度相同。返回局部对象 result 时，编译器会进行返回值优化或调用拷贝/移动机制。
    Vector add(const Vector& other) const {
        if (size != other.size) {
            throw invalid_argument("向量维度不同，不能相加。");
        }

        Vector result(size);
        for (int i = 0; i < size; ++i) {
            result.data[i] = data[i] + other.data[i];
        }

        return result;
    }

    // 点乘公式：sum(data[i] * other.data[i])，同样要求两个向量维度一致。
    int dot(const Vector& other) const {
        if (size != other.size) {
            throw invalid_argument("向量维度不同，不能点乘。");
        }

        int result = 0;
        for (int i = 0; i < size; ++i) {
            result += data[i] * other.data[i];
        }

        return result;
    }
};

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");

    cout << "========== 实验 2.2：一维向量类 ==========" << endl;

    try {
        cout << "\n【第一部分：普通对象测试】" << endl;
        Vector V1(8);
        Vector V2(8);
        Vector V3(8);

        V1.input("V1");
        V2.input("V2");

        // add 返回一个新的临时 Vector，随后通过 operator= 赋值给 V3。
        V3 = V1.add(V2);

        V1.print("V1");
        V2.print("V2");
        V3.print("V3 = V1 + V2");
        cout << "V1 和 V2 的点乘结果: " << V1.dot(V2) << endl;

        cout << "\n【测试自赋值】" << endl;
        V3 = V3;
        V3.print("V3");

        cout << "\n【第二部分：动态对象指针测试】" << endl;
        // 动态创建对象指针：new Vector 会先申请对象空间，再调用构造函数。
        Vector* pV1 = new Vector(6);
        Vector* pV2 = new Vector(6);

        pV1->input("pV1");
        pV2->input("pV2");

        // pV2 是指针，*pV2 得到它指向的 Vector 对象；-> 用于通过指针调用成员函数。
        Vector temp = pV1->add(*pV2);
        Vector* pV3 = new Vector(temp);

        pV1->print("pV1");
        pV2->print("pV2");
        pV3->print("pV3 = pV1 + pV2");
        cout << "pV1 和 pV2 的点乘结果: " << pV1->dot(*pV2) << endl;

        // delete 动态对象时会自动调用析构函数，析构函数内部再 delete[] 元素数组。
        delete pV1;
        delete pV2;
        delete pV3;

        cout << "\n========== 实验结束 ==========" << endl;
    } catch (const exception& e) {
        cerr << "程序出现错误: " << e.what() << endl;
        return 1;
    }

    system("pause");
    return 0;
}
