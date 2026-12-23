#ifndef LINKEDLIST_HPP
#define LINKEDLIST_HPP

#include <stdexcept>

template<typename T>
class Node
{
public:
    T data;
    Node<T>* next;

    Node();
    Node(const T& value, Node<T>* nextNodeAddress = nullptr);
};

template<typename T>
Node<T>::Node() : data(T{}), next(nullptr) {}

template<typename T>
Node<T>::Node(const T& value, Node<T>* nextNodeAddress) : data(value), next(nextNodeAddress) {}

template<typename T>
class sLinkedList
{
private:
    Node<T>* head;
    Node<T>* tail;
    int count;
public:
    sLinkedList();
    sLinkedList(const sLinkedList<T>& other);
    sLinkedList<T>& operator=(const sLinkedList<T>& other);
    ~sLinkedList();
    void push_front(const T& value);
    void push_back(const T& value);
    void insert(int pos, const T& value);
    void erase(int pos);
    void clear();
    T pop_front();
    T& at(int pos);
    const T& at(int pos) const;
    T& front();
    const T& front() const;
    T& back();
    const T& back() const;
    bool empty() const;
    int size() const;
    bool contains(const T& value) const;
};

template<typename T>
sLinkedList<T>::sLinkedList() : head(nullptr), tail(nullptr), count(0) {}

template<typename T>
sLinkedList<T>::sLinkedList(const sLinkedList<T>& other) : sLinkedList()
{
    Node<T>* ptr = other.head;
    while (ptr != nullptr)
    {
        push_back(ptr->data);
        ptr = ptr->next;
    }
}

template<typename T>
sLinkedList<T>& sLinkedList<T>::operator=(const sLinkedList<T>& other)
{
    if (this == &other)
        return *this;

    clear();

    Node<T>* ptr = other.head;
    while (ptr != nullptr)
    {
        push_back(ptr->data);
        ptr = ptr->next;
    }

    return *this;
}

template<typename T>
sLinkedList<T>::~sLinkedList() { clear(); }

template<typename T>
void sLinkedList<T>::push_front(const T& value)
{
    Node<T>* newNode = new Node<T>(value);
    newNode->next = head;
    head = newNode;
    if (tail == nullptr)
        tail = head;

    count++;
}

template<typename T>
void sLinkedList<T>::push_back(const T& value)
{
    Node<T>* newNode = new Node<T>(value);
    if (tail == nullptr)
        head = tail = newNode;
    else
    {
        tail->next = newNode;
        tail = newNode;
    }

    count++;
}

template<typename T>
void sLinkedList<T>::insert(int pos, const T& value)
{
    if (pos < 0 || pos > count)
        return;

    Node<T>* newNode = new Node<T>(value);

    // Case 1: Add to head O(1)
    if (pos == 0)
    {
        newNode->next = head;
        head = newNode;
        if (tail == nullptr)
            tail = head;
    }
    else if (pos == count) // Case 2: Add to tail O(1)
    {
        tail->next = newNode;
        tail = newNode;
    }
    else // Case 3: Add in between O(N)
    {
        Node<T>* ptr = head;
        for (int i = 0; i < pos - 1; i++)
            ptr = ptr->next; // Advance pointer to index-1

        newNode->next = ptr->next;
        ptr->next = newNode;
    }

    count++;
}

template<typename T>
void sLinkedList<T>::erase(int pos)
{
    if (pos < 0 || pos >= count)
        return;

    // Case 1: Erase head O(1)
    if (pos == 0)
    {
        Node<T>* ptr = head;
        head = head->next;
        delete ptr;
        if (head == nullptr)
            tail = nullptr;
    }
    else // Case 2: Erasing in between or tail O(N)
    {
        Node<T>* ptr = head;
        for (int i = 0; i < pos - 1; i++)
            ptr = ptr->next; // Advance pointer to index-1

        Node<T>* deletedItem = ptr->next;
        ptr->next = deletedItem->next;
        delete deletedItem;
        if (ptr->next == nullptr) // If the tail is deleted then set tail to ptr
            tail = ptr;
    }

    count--;
}

template<typename T>
void sLinkedList<T>::clear()
{
    while (head != nullptr)
    {
        Node<T>* ptr = head;
        head = head->next;
        delete ptr;
    }

    tail = nullptr;
    count = 0;
}

template<typename T>
T sLinkedList<T>::pop_front()
{
    if (head == nullptr) throw std::out_of_range("sLinkedList is empty");

    Node<T>* ptr = head;
    T valueDeleted = ptr->data;
    head = head->next;
    delete ptr;
    if (head == nullptr)
        tail = nullptr;

    count--;
    return valueDeleted;
}

template<typename T>
T& sLinkedList<T>::at(int pos)
{
    if (pos < 0 || pos >= count) throw std::out_of_range("Index out of bounds");

    Node<T>* ptr = head;
    for (int i = 0; i < pos; i++)
        ptr = ptr->next;

    return ptr->data;
}

template<typename T>
const T& sLinkedList<T>::at(int pos) const
{
    if (pos < 0 || pos >= count) throw std::out_of_range("Index out of bounds");

    Node<T>* ptr = head;
    for (int i = 0; i < pos; i++)
        ptr = ptr->next;

    return ptr->data;
}

template<typename T>
T& sLinkedList<T>::front()
{
    if (head == nullptr) throw std::out_of_range("sLinkedList is empty");
    return head->data;
}

template<typename T>
const T& sLinkedList<T>::front() const
{
    if (head == nullptr) throw std::out_of_range("sLinkedList is empty");
    return head->data;
}

template<typename T>
T& sLinkedList<T>::back()
{
    if (tail == nullptr) throw std::out_of_range("sLinkedList is empty");
    return tail->data;
}

template<typename T>
const T& sLinkedList<T>::back() const
{
    if (tail == nullptr) throw std::out_of_range("sLinkedList is empty");
    return tail->data;
}

template<typename T>
bool sLinkedList<T>::empty() const { return head == nullptr; }

template<typename T>
int sLinkedList<T>::size() const { return count; }

template<typename T>
bool sLinkedList<T>::contains(const T& value) const
{
    Node<T>* ptr = head;
    while (ptr != nullptr)
    {
        if (ptr->data == value)
            return true;
        ptr = ptr->next;
    }
    return false;
}

#endif // LINKEDLIST_HPP