#include <iostream>
#include <thread>
#include <semaphore.h>   
#include <unistd.h> 
using namespace std;

constexpr int BUFFER_SIZE = 5;
constexpr int NUM_PRODUCERS = 2;
constexpr int NUM_CONSUMERS = 2;
constexpr int ITEMS_PER_PRODUCER = 5;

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

LinkedList buffer;

sem_t empty_sem;
sem_t full_sem;
sem_t mtx;

void producer(int id) {
    for (int i = 0; i < ITEMS_PER_PRODUCER; i++) {
        int item = id * 100 + i;

        sem_wait(&empty_sem);  
        sem_wait(&mtx);       

        buffer.push(item);
        cout << "[Виробник " << id << "] виробив: " << item << "  | розмір буфера: " << buffer.size << "\n";

        sem_post(&mtx);      
        sem_post(&full_sem);  

        usleep(100000);       
    }
}

void consumer(int id) {
    int consume = (NUM_PRODUCERS * ITEMS_PER_PRODUCER) / NUM_CONSUMERS;

    for (int i = 0; i < consume; i++) {
        sem_wait(&full_sem);  
        sem_wait(&mtx);       

        int item = buffer.pop();
        cout << "[Споживач  " << id << "] спожив:  " << item << "  | розмір буфера: " << buffer.size << "\n";

        sem_post(&mtx);        
        sem_post(&empty_sem);  

        usleep(150000);      
    }
}

int main() {
    thread producers[NUM_PRODUCERS];
    thread consumers[NUM_CONSUMERS];

    sem_init(&empty_sem, 0, BUFFER_SIZE);
    sem_init(&full_sem,  0, 0);
    sem_init(&mtx,       0, 1);

    cout << "=== Виробники/Споживачі | буфер: " << BUFFER_SIZE << " | виробники: " << NUM_PRODUCERS << " | споживачі: " << NUM_CONSUMERS << " ===\n\n";

    for (int i = 0; i < NUM_PRODUCERS; i++)
        producers[i] = thread(producer, i + 1);

    for (int i = 0; i < NUM_CONSUMERS; i++)
        consumers[i] = thread(consumer, i + 1);

    for (int i = 0; i < NUM_PRODUCERS; i++) 
        producers[i].join();

    for (int i = 0; i < NUM_CONSUMERS; i++) 
        consumers[i].join();

    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);
    sem_destroy(&mtx);

    cout << "\nГотово. Буфер порожній: " << (buffer.size == 0 ? "так" : "ні") << "\n";
    return 0;
}
