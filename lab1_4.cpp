#include <iostream>
#include <thread>
#include <semaphore.h>
#include <unistd.h>

using namespace std;

constexpr int WAITING_CHAIRS = 3;
constexpr int NUM_CUSTOMERS = 8;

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

LinkedList waiting_room;

sem_t customers;
sem_t barber_ready;
sem_t mtx;

void barber_thread() {
    while (true) {
        sem_wait(&customers);

        sem_wait(&mtx);
        int client = waiting_room.pop();
        sem_post(&barber_ready);
        sem_post(&mtx);

        cout << "[Цирульник] стриже клієнта " << client << "...\n";
        usleep(400000);
        cout << "[Цирульник] стрижка клієнта " << client << " завершена\n";
    }
}

void customer_thread(int id) {
    usleep(id * 150000);

    sem_wait(&mtx);

    if (waiting_room.size < WAITING_CHAIRS) {
        waiting_room.push(id);
        cout << "[Клієнт " << id << "] сів чекати (у залі: " << waiting_room.size << "/" << WAITING_CHAIRS << ")\n";

        sem_post(&customers);
        sem_post(&mtx);

        sem_wait(&barber_ready);
        cout << "[Клієнт " << id << "] стрижеться\n";
    } else {
        cout << "[Клієнт " << id << "] місць немає — пішов геть\n";
        sem_post(&mtx);
    }
}

int main() {
    sem_init(&customers, 0, 0);
    sem_init(&barber_ready, 0, 0);
    sem_init(&mtx, 0, 1);

    cout << "=== Сплячий цирульник | крісел у залі: " << WAITING_CHAIRS << " | клієнтів: " << NUM_CUSTOMERS << " ===\n\n";

    thread barber(barber_thread);
    barber.detach();

    thread customers_t[NUM_CUSTOMERS];
    for (int i = 0; i < NUM_CUSTOMERS; i++)
        customers_t[i] = thread(customer_thread, i + 1);

    for (int i = 0; i < NUM_CUSTOMERS; i++) 
        customers_t[i].join();

    usleep(600000);

    cout << "\n=== Усі клієнти оброблені. Зал порожній: " << (waiting_room.size == 0 ? "так" : "ні") << " ===\n";

    sem_destroy(&customers);
    sem_destroy(&barber_ready);
    sem_destroy(&mtx);

    return 0;
}
