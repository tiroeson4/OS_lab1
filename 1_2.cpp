#include <iostream>
#include <thread>
#include <windows.h>
using namespace std;

constexpr int N = 5;
constexpr int MEALS = 4;
constexpr int THINK_MIN = 400;
constexpr int THINK_MAX = 1000;
constexpr int EAT_MIN = 300;
constexpr int EAT_MAX = 800;

struct Node {
    int data;
    Node *next;
};

struct LinkedList {
    Node *head = nullptr;
    Node *tail = nullptr;
    int size = 0;

    void push(int data) {
        Node *node = new Node{data, nullptr};
        if (tail) tail->next = node;
        else head = node;
        tail = node;
        size++;
    }

    int pop() {
        if (!head) return -1;
        Node *node = head;
        int data = node->data;
        head = node->next;
        if (!head) tail = nullptr;
        delete node;
        size--;
        return data;
    }
};

LinkedList eating;

HANDLE forks[N];
HANDLE mtx;

void philosopher(int id) {
    int left = id - 1;
    int right = id % N;
    int first = (left < right) ? left : right;
    int second = (left < right) ? right : left;

    for (int meal = 0; meal < MEALS; meal++) {
        WaitForSingleObject(mtx, INFINITE);
        cout << "[Філософ " << id << "] думає\n";
        ReleaseMutex(mtx);
        Sleep(THINK_MIN + rand() % (THINK_MAX - THINK_MIN + 1));

        WaitForSingleObject(mtx, INFINITE);
        cout << "[Філософ " << id << "] голодний, чекає виделки " << first << " та " << second << "\n";
        ReleaseMutex(mtx);

        WaitForSingleObject(forks[first], INFINITE);
        WaitForSingleObject(forks[second], INFINITE);

        WaitForSingleObject(mtx, INFINITE);
        eating.push(id);
        cout << "[Філософ " << id << "] їсть (прийом " << meal + 1 << "/" << MEALS << ") | за столом: " << eating.size << "\n";
        ReleaseMutex(mtx);

        Sleep(EAT_MIN + rand() % (EAT_MAX - EAT_MIN + 1));

        SetEvent(forks[first]);
        SetEvent(forks[second]);

        WaitForSingleObject(mtx, INFINITE);
        eating.pop();
        cout << "[Філософ " << id << "] поклав виделки " << first << " та " << second << "\n";
        ReleaseMutex(mtx);
    }

    WaitForSingleObject(mtx, INFINITE);
    cout << "[Філософ " << id << "] завершив трапезу\n";
    ReleaseMutex(mtx);
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    srand(GetTickCount());

    mtx = CreateMutex(nullptr, FALSE, nullptr);

    for (int i = 0; i < N; i++)
        forks[i] = CreateEvent(nullptr, FALSE, TRUE, nullptr);

    cout << "=== Обідаючі філософи (WIN32 Events) | філософів: " << N << " | прийомів: " << MEALS << " ===\n\n";

    thread philosophers[N];
    for (int i = 0; i < N; i++)
        philosophers[i] = thread(philosopher, i + 1);

    for (int i = 0; i < N; i++)
        philosophers[i].join();

    cout << "\n=== Трапеза завершена. Список порожній: " << (eating.size == 0 ? "так" : "ні") << " ===\n";

    for (int i = 0; i < N; i++) CloseHandle(forks[i]);
    CloseHandle(mtx);

    return 0;
}
