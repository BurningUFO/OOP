#include <iostream>
#include <iomanip> // 引入 iomanip 库，用于格式化输出 (setw)
#include <clocale>
#include <windows.h>

/*
 * 生成 exe:
 *   g++ "exp-1.cpp" -o "exp-1.exe"
 * 运行:
 *   .\exp-1.exe
 */

using namespace std;

/*
 * 基础实验 1：动态二维数组
 *
 * 课程知识点对应：
 * 1. 指针与动态内存：二维数组没有使用固定大小的栈数组，而是用 int** 和 new[] 在堆区申请。
 * 2. 函数重构：申请、输入、输出、求和、查最大值、释放内存分别封装成函数，main 只保留主流程。
 * 3. 引用参数：findMaxArray 使用 int& 返回最大值所在行列，体现“引用是实参别名”。
 * 4. new[] / delete[] 配对：每一行用 new int[cols] 申请，所以释放时必须逐行 delete[]，最后释放指针数组。
 *
 *
 * - arr 是一个“指针数组”，arr[i] 指向第 i 行的连续 int 空间。
 * - 释放顺序必须和申请层次对应：先释放每一行，再释放保存行指针的数组。
 */




 // 1. 动态申请二维数组空间函数
int** allocateArray(int rows, int cols) {
    // 申请主框架：rows 个 int* 类型的指针
    int** arr = new int*[rows];
    for (int i = 0; i < rows; ++i) {
        // 申请具体空间：每个指针指向 cols 个 int 类型的连续空间
        arr[i] = new int[cols]; 
    }
    return arr;
}

// 2. 定义数组初始化函数 (从 cin 中输入)
void initArray(int** arr, int rows, int cols) {
    cout << "请输入 " << rows * cols << " 个整数用于初始化数组:\n";
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            cin >> arr[i][j];
        }
    }
}

// 3. 定义数组输出函数 (格式化输出到 cout)
void printArray(int** arr, int rows, int cols) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            // setw(5) 表示每个数字占据 5 个字符宽度，使矩阵对齐，非常整洁
            cout << setw(5) << arr[i][j] << " ";
        }
        cout << endl; // 每输出完一行换行
    }
}

// 4. 定义数组元素累加函数
int sumArray(int** arr, int rows, int cols) {
    int sum = 0;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            sum += arr[i][j];
        }
    }
    return sum;
}

// 5. 定义数组元素最大值查找函数 (利用 C++ 的引用 & 返回行号和列号)
int findMaxArray(int** arr, int rows, int cols, int& maxRow, int& maxCol) {
    int maxVal = arr[0][0]; // 假设第一个元素是最大的
    maxRow = 0;
    maxCol = 0;
    
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            if (arr[i][j] > maxVal) {
                maxVal = arr[i][j];
                maxRow = i; // 更新最大值所在的行
                maxCol = j; // 更新最大值所在的列
            }
        }
    }
    return maxVal; // 函数本身的返回值是最大值
}

// 6. 释放数组空间函数 (核心考点：防止内存泄漏)
void freeArray(int** arr, int rows) {
    for (int i = 0; i < rows; ++i) {
        delete[] arr[i]; // 先释放每一行的空间
    }
    delete[] arr; // 最后释放存放指针的数组
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF-8");

    int rows = 3;
    int cols = 6;

    cout << "========== 实验 1: 二维数组测试 ==========\n" << endl;

    // (1) 动态申请两个数组 B1, B2。
    // 注意这里没有写 int B1[3][6]，而是把数组空间放到堆上，体现实验对 new 动态申请的要求。
    int** B1 = allocateArray(rows, cols);
    int** B2 = allocateArray(rows, cols);

    // (2) 初始化 B1, B2
    cout << "【初始化 B1】" << endl;
    initArray(B1, rows, cols);
    
    cout << "\n【初始化 B2】" << endl;
    initArray(B2, rows, cols);

    // 顺便打印出来检查一下格式化是否美观
    cout << "\n--- B1 数组内容 ---" << endl;
    printArray(B1, rows, cols);
    cout << "\n--- B2 数组内容 ---" << endl;
    printArray(B2, rows, cols);

    // (3) 计算并输出 B1 的元素总和。
    // 求和函数只读取数组内容，不负责输入输出，职责单一，便于复用和单独测试。
    int sumB1 = sumArray(B1, rows, cols);
    cout << "\n=> B1 数组的元素总和为: " << sumB1 << endl;

    // (4) 计算并输出 B2 的最大元素及位置。
    // maxRow/maxCol 通过引用传入，函数内部修改后，main 中能直接得到结果。
    int maxRow, maxCol;
    // maxRow 和 maxCol 传入后，会被 findMaxArray 内部直接修改赋值
    int maxB2 = findMaxArray(B2, rows, cols, maxRow, maxCol); 
    
    // 注意：日常习惯中，行和列从 1 开始数，而数组索引从 0 开始。报告中建议把两种都写上，显得严谨。
    cout << "=> B2 数组的最大元素为: " << maxB2 
         << " ，位于第 " << maxRow + 1 << " 行，第 " << maxCol + 1 
         << " 列。(数组索引为 [" << maxRow << "][" << maxCol << "])" << endl;

    // (5) 释放数组空间 B1, B2。
    // 如果只 delete[] arr 而不释放每一行，会造成每行 int 数组泄漏。
    freeArray(B1, rows);
    freeArray(B2, rows);
    
    cout << "\n=> 内存已安全释放，程序结束。" << endl;
    system("pause");
    return 0;
}
