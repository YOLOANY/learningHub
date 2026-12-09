#include <iostream>
#include <cstring>   // strlen strcpy
using namespace std;

struct Info {
    char _name[20];
    int _role;   // 0老师，1学生
    union {
        double score;       // 学生用：分数
        char course[20];    // 老师用：授课科目
    }_sc;

    // 构造函数：role区分，只给联合体对应成员赋值，避免覆盖
    Info(const char name[], int role, double s, const char c[]) {
        strcpy(_name, name);
        _role = role;
        if (_role == 0) {
            // 老师：只用course，忽略分数s
            strcpy(_sc.course, c);
        } else {
            // 学生：只用score，忽略课程c
            _sc.score = s;
        }
    }
};

int main() {
    Info a[4] = {
        Info("周老师", 0, 0, "CGaGa"),
        Info("周老师", 0, 0, "Python"),
        Info("周同学", 1, 90, ""),
        Info("肖同学", 1, 88, ""),
    };

    for (int i = 0; i < 4; ++i) {
        if (a[i]._role == 0) {
            cout << a[i]._name << "是一位老师，他是教" << a[i]._sc.course << "的" << endl;
        }
        else if(a[i]._role == 1) {
            cout << a[i]._name << "是一位学生，他的分数是" << a[i]._sc.score << endl;
        }
    }
    return 0;
}
