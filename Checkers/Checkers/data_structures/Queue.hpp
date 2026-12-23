#ifndef QUEUE_HPP
#define QUEUE_HPP

#include "LinkedList.hpp"

template<typename T>
class Queue
{
private:
    sLinkedList<T> sll;
public:
    Queue() = default;
    void push(const T& value) { sll.push_back(value); }
    T pop() { return sll.pop_front(); }
    T& front() { return sll.front(); }
    const T& front() const { return sll.front(); }
    T& back() { return sll.back(); }
    const T& back() const { return sll.back(); }
    bool empty() const { return sll.empty(); }
    int size() const { return sll.size(); }
    void clear() { sll.clear(); }
};

#endif // QUEUE_HPP
