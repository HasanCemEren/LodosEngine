#pragma once
#include <functional>
#include <vector>
#include <deque>
#include <ranges>

struct DeletionQueue {
    std::deque<std::function<void()>> deleters;
    void push(std::function<void()> function) {
        deleters.push_back(function);
    }

    void flush() {
        for(auto& deleter : std::views::reverse(deleters)) {
            deleter(); 
        }
        deleters.clear();
    }
};