#include <iostream>
using namespace std;

/*
const和指针的关系：
    1. const在*前面：指向的内容不可修改，指针本身可以修改
        const int* p; 
        int const* p; 
    2. const在*后面：指针本身不可修改，指向的内容可以修改
        int* const p; 
    3. const在*前后：指针本身不可修改，指向的内容也不可修改
        const int* const p; 
*/

int main() {
    int a = 1;
    int b = 2;

    // 指针常量：int* const p
    // const在*后面：指针本身不可修改，指向的内容可以改
    int* const p = &a;
    // p = &b;   // 错误，不能修改指针p的指向
    *p = 6;      // 可以修改p指向的内存里的值
    cout << "a = " << a << endl; //输出 a = 6

    return 0;
}
