#ifndef STACK_HPP
#define STACK_HPP

#include "LinkedList.hpp"

template<typename T>
class Stack
{
private:
    sLinkedList<T> sll;
public:
    Stack() = default;
    void push(const T& value) { sll.push_front(value); }
    T pop() { return sll.pop_front(); }
    T& top() { return sll.front(); }
    const T& top() const { return sll.front(); }
    bool empty() const { return sll.empty(); }
    int size() const { return sll.size(); }
    void clear() { sll.clear(); }
};

#endif // STACK_HPP
