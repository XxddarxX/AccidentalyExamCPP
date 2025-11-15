#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <thread>
#include <mutex>
#include <algorithm>
#include <stdexcept>

using namespace std;

class Person {
protected:
    int id;
    string n;
public:
    explicit Person(int i = 0, const string& s = "") : id(i), n(s) {}
    virtual string role() const { return "Person"; }
    int getId() const { return id; }
    const string& getName() const { return n; }
    virtual ~Person() = default;
};

class Teacher : public Person {
public:
    explicit Teacher(int i = 0, const string& s = "") : Person(i, s) {}
    string role() const override { return "Teacher"; }
};

class Student : public Person {
public:
    explicit Student(int i = 0, const string& s = "") : Person(i, s) {}
    string role() const override { return "Student"; }
};

class DuplicateEnroll : public runtime_error {
public:
    explicit DuplicateEnroll(const string& m) : runtime_error(m) {}
};

template<typename T>
class DynArr {
    T* a;
    int sz;
public:
    explicit DynArr(int n = 0) : a(nullptr), sz(n) {
        if (sz > 0) a = new T[sz];
    }
    DynArr(const DynArr& o) : a(nullptr), sz(o.sz) {
        if (sz > 0) {
            a = new T[sz];
            for (int i = 0; i < sz; i++) a[i] = o.a[i];
        }
    }
    ~DynArr() { delete[] a; }
    int size() const { return sz; }
    T& operator[](int i) { return a[i]; }
    const T& operator[](int i) const { return a[i]; }
};

class Course {
    string nm;
    int year;
    Teacher t;
    Student** studs;
    int cap;
    int cnt;
    int** att;
    mutex m;
public:
    explicit Course(const string& s = "", int c = 10, const Teacher& tea = Teacher()) :
        nm(s), year(2025), t(tea), studs(nullptr), cap(c), cnt(0), att(nullptr)
    {
        studs = new Student * [cap];
        for (int i = 0; i < cap; i++) studs[i] = nullptr;
        att = new int* [cap];
        for (int i = 0; i < cap; i++) {
            att[i] = new int[4];
            for (int j = 0; j < 4; j++) att[i][j] = 0;
        }
    }
    Course(const Course& o) : nm(o.nm), year(o.year), t(o.t), cap(o.cap), cnt(o.cnt) {
        studs = new Student * [cap];
        for (int i = 0; i < cap; i++) studs[i] = o.studs[i];
        att = new int* [cap];
        for (int i = 0; i < cap; i++) {
            att[i] = new int[4];
            for (int j = 0; j < 4; j++) att[i][j] = o.att[i][j];
        }
    }
    Course& operator=(const Course& o) {
        if (this == &o) return *this;
        for (int i = 0; i < cap; i++) delete[] att[i];
        delete[] att;
        delete[] studs;
        nm = o.nm; year = o.year; t = o.t; cap = o.cap; cnt = o.cnt;
        studs = new Student * [cap];
        for (int i = 0; i < cap; i++) studs[i] = o.studs[i];
        att = new int* [cap];
        for (int i = 0; i < cap; i++) {
            att[i] = new int[4];
            for (int j = 0; j < 4; j++) att[i][j] = o.att[i][j];
        }
        return *this;
    }
    ~Course() {
        for (int i = 0; i < cap; i++) delete[] att[i];
        delete[] att;
        delete[] studs;
    }
    const string& getName() const { return nm; }
    int getCnt() const { return cnt; }
    const Teacher& getTeacher() const { return t; }
    void addStudent(Student* s) {
        lock_guard<mutex> lk(m);
        for (int i = 0; i < cnt; i++) {
            if (studs[i]->getId() == s->getId()) throw DuplicateEnroll("dup");
        }
        if (cnt >= cap) throw runtime_error("full");
        studs[cnt++] = s;
    }
    void markAttend(int sid, int week) {
        for (int i = 0; i < cnt; i++) {
            if (studs[i]->getId() == sid) {
                if (week >= 0 && week < 4) att[i][week] = 1;
            }
        }
    }
    void pr() const {
        cout << "Course: " << nm << " Year:" << year << " T:" << t.getName() << " Count:" << cnt << "\n";
        cout << "List:\n";
        for (int i = 0; i < cnt; i++) cout << i + 1 << ") " << studs[i]->getId() << " " << studs[i]->getName() << "\n";
    }
    friend bool operator<(const Course& a, const Course& b) {
        return a.cnt < b.cnt;
    }
    void save(ofstream& f) const {
        f << nm << "|" << year << "|" << t.getId() << "|" << t.getName() << "|" << cnt;
        for (int i = 0; i < cnt; i++) f << "|" << studs[i]->getId() << "#" << studs[i]->getName();
        f << "\n";
    }
};

void saveAll(const vector<Student>& ss, const vector<Teacher>& tt, const vector<Course>& cc) {
    ofstream f1("students.txt");
    for (auto& s : ss) f1 << s.getId() << "|" << s.getName() << "\n";
    f1.close();
    ofstream f2("teachers.txt");
    for (auto& t : tt) f2 << t.getId() << "|" << t.getName() << "\n";
    f2.close();
    ofstream f3("courses.txt");
    for (auto& c : cc) c.save(f3);
    f3.close();
}

int main() {
    vector<Student> S;
    vector<Teacher> T;
    vector<Course> C;
    S.emplace_back(1, "Olya");
    S.emplace_back(2, "Ivan");
    S.emplace_back(3, "Petro");
    S.emplace_back(4, "Anna");
    T.emplace_back(1, "ProfA");
    T.emplace_back(2, "ProfB");
    Course c1("Math", 3, T[0]);
    Course c2("Phys", 4, T[1]);
    C.push_back(c1);
    C.push_back(c2);
    auto enroll = [&](Course& c, Student* s) {
        try {
            c.addStudent(s);
            for (int w = 0; w < 4; w++) {
                c.markAttend(s->getId(), w);
            }
        }
        catch (const DuplicateEnroll& e) {
            cout << "Dup enroll " << s->getId() << " to " << c.getName() << "\n";
        }
        catch (const exception& e) {
            cout << "Err " << e.what() << "\n";
        }
        };
    vector<thread> ths;
    ths.emplace_back(enroll, ref(C[0]), &S[0]);
    ths.emplace_back(enroll, ref(C[0]), &S[1]);
    ths.emplace_back(enroll, ref(C[0]), &S[0]);
    ths.emplace_back(enroll, ref(C[1]), &S[2]);
    for (auto& t : ths) t.join();
    try {
        C[0].addStudent(&S[3]);
    }
    catch (const exception& e) {
        cout << "Add err " << e.what() << "\n";
    }
    for (auto& c : C) c.pr();
    sort(C.begin(), C.end());
    cout << "After sort by count:\n";
    for (auto& c : C) cout << c.getName() << " cnt=" << c.getCnt() << "\n";
    saveAll(S, T, C);
    return 0;
}
