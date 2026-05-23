#include <iostream>
#include <thread>
#include <windows.h>
using namespace std;

constexpr int NUM_READERS = 4;
constexpr int NUM_WRITERS = 2;
constexpr int READS_PER_READER = 5;
constexpr int WRITES_PER_WRITER = 4;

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

LinkedList shared_list;

int readers = 0;
CRITICAL_SECTION cs_readers;
CRITICAL_SECTION cs_resource;
CRITICAL_SECTION cs_console;

void reader(int id) {
    for (int i = 0; i < READS_PER_READER; i++) {
        Sleep(100 + rand() % 400);

        EnterCriticalSection(&cs_readers);
        readers++;
        if (readers == 1)
            EnterCriticalSection(&cs_resource);
        LeaveCriticalSection(&cs_readers);

        EnterCriticalSection(&cs_console);
        cout << "[Читач " << id << "] читає | розмір: " << shared_list.size;
        if (shared_list.head) cout << " | head: " << shared_list.head->data;
        cout << " | читачів зараз: " << readers << "\n";
        LeaveCriticalSection(&cs_console);

        Sleep(100 + rand() % 200);

        EnterCriticalSection(&cs_readers);
        readers--;
        if (readers == 0)
            LeaveCriticalSection(&cs_resource);
        LeaveCriticalSection(&cs_readers);
    }

    EnterCriticalSection(&cs_console);
    cout << "[Читач " << id << "] завершив\n";
    LeaveCriticalSection(&cs_console);
}

void writer(int id) {
    for (int i = 0; i < WRITES_PER_WRITER; i++) {
        Sleep(200 + rand() % 500);

        EnterCriticalSection(&cs_resource);

        int value = id * 100 + i;
        shared_list.push(value);

        EnterCriticalSection(&cs_console);
        cout << "[Письменник " << id << "] записав: " << value << " | розмір: " << shared_list.size << "\n";
        LeaveCriticalSection(&cs_console);

        Sleep(100 + rand() % 200);

        LeaveCriticalSection(&cs_resource);
    }

    EnterCriticalSection(&cs_console);
    cout << "[Письменник " << id << "] завершив\n";
    LeaveCriticalSection(&cs_console);
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    srand(GetTickCount());

    InitializeCriticalSection(&cs_readers);
    InitializeCriticalSection(&cs_resource);
    InitializeCriticalSection(&cs_console);

    cout << "=== Читачі/Письменники (WIN32 Critical Sections) | читачів: " << NUM_READERS << " | письменників: " << NUM_WRITERS << " ===\n\n";

    thread readers_t[NUM_READERS];
    thread writers_t[NUM_WRITERS];

    for (int i = 0; i < NUM_READERS; i++)
        readers_t[i] = thread(reader, i + 1);
    for (int i = 0; i < NUM_WRITERS; i++)
        writers_t[i] = thread(writer, i + 1);

    for (int i = 0; i < NUM_READERS; i++)
        readers_t[i].join();
    for (int i = 0; i < NUM_WRITERS; i++)
        writers_t[i].join();

    cout << "\n=== Завершено. Розмір списку: " << shared_list.size << " ===\n";

    DeleteCriticalSection(&cs_readers);
    DeleteCriticalSection(&cs_resource);
    DeleteCriticalSection(&cs_console);

    return 0;
}
