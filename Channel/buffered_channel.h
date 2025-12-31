#ifndef BUFFERED_CHANNEL_H_
#define BUFFERED_CHANNEL_H_

#include <deque>
#include <utility>
#include <mutex>
#include <condition_variable>
#include <stdexcept>

template<class T>
class BufferedChannel {
public:
    explicit BufferedChannel(int size);

    void Send(T value);

    std::pair<T, bool> Recv();

    void Close();

private:
    const int buffer_size;
    std::deque<T> buffer;
    bool closed = false;
    mutable std::mutex mtx;
    std::condition_variable not_full;
    std::condition_variable not_empty;
};

template<class T>
BufferedChannel<T>::BufferedChannel(int size)
    : buffer_size(size), closed(false) {
}

template<class T>
void BufferedChannel<T>::Send(T value) {
    std::unique_lock<std::mutex> lock(mtx);
    not_full.wait(lock, [this]() {
        return closed || static_cast<int>(buffer.size()) < buffer_size;
    });

    if (closed) {
        throw std::runtime_error("Cannot send to a closed channel");
    }

    buffer.push_back(std::move(value));
    not_empty.notify_one();
}

template<class T>
std::pair<T, bool> BufferedChannel<T>::Recv() {
    std::unique_lock<std::mutex> lock(mtx);
    not_empty.wait(lock, [this]() {
        return !buffer.empty() || closed;
    });

    if (!buffer.empty()) {
        T value = std::move(buffer.front());
        buffer.pop_front();
        not_full.notify_one();
        return {std::move(value), true};
    }
    return {T{}, false};
}

template<class T>
void BufferedChannel<T>::Close() {
    std::lock_guard<std::mutex> lock(mtx);
    if (closed) return;
    closed = true;
    not_full.notify_all();
    not_empty.notify_all();
}

#endif // BUFFERED_CHANNEL_H_