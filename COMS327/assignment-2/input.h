#ifndef _INPUT_H
#define _INPUT_H

#include <atomic>
#include <mutex>
#include <queue>
#include <thread>
#include <unistd.h>
#include <sys/select.h>

class InputHandler {
public:
    InputHandler() : running_(false) {}
    ~InputHandler() { stop(); }

    void start() {
        running_ = true;
        thread_ = std::thread(&InputHandler::threadproc, this);
    }

    void stop() {
        running_ = false;
        if (thread_.joinable())
            thread_.join();
    }

    bool has_input() {
        std::lock_guard<std::mutex> lock(mutex_);
        return !queue_.empty();
    }

    int poll() {
        std::lock_guard<std::mutex> lock(mutex_);
        int key = queue_.front();
        queue_.pop();
        return key;
    }

private:
    void threadproc() {
        // "we love POSIX (we don't love POSIX)"
        //                   - this post was made by Win32 gang
        while (running_) {
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds); // add stdin to the file descriptor set
            timeval tv { 0, 100000 };
            int ready = select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv); // check stdin for data
            if (ready <= 0) continue; // nothing in stdin
            unsigned char ch;
            ssize_t n = read(STDIN_FILENO, &ch, 1); // read one byte (unsigned char) from stdin into ch
            if (n == 1) { // if we read a byte, then push the byte to queue
                std::lock_guard<std::mutex> lock(mutex_);
                queue_.push(ch);
            }
        }
    }

    std::atomic<bool> running_;
    std::thread       thread_;
    std::mutex        mutex_;
    std::queue<int>   queue_;
};

#endif