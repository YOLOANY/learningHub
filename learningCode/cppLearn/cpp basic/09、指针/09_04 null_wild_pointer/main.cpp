#include <iostream>
using namespace std;

/*
空指针：不指向任何变量的指针（指向地址为0/NULL的指针）
野指针：指向一个已经释放的内存空间的指针（指向一个不确定的地址的指针）
*/

int main() {
    // 1. 空指针
    int* p = NULL;
    //cout << *p << endl;  // 禁止解引用空指针！程序直接崩溃

    // 2. 野指针
    p = (int *)0x121412;
    //cout << *p << endl;  // 禁止解引用野指针！程序崩溃

    return 0;
}

