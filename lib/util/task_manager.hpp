#pragma once
#include "inplace_vector.hpp"
#include <Arduino.h>

template<std::size_t MAX_TASKS>
class task_manager {
public:
    using time = unsigned long;
    using runner = void (*)();

private:
    struct task {
        time m_last_ms = 0;
        time m_interval_ms;
        runner m_runner;

        task(time now, time interval_ms, runner runner)
            : m_last_ms{now},
              m_interval_ms{interval_ms},
              m_runner{runner}
        {
        }
    };

    inplace_vector<task, MAX_TASKS> tasks{};

public:
    void add_task(time interval_ms, runner runner, bool run_now = false)
    {
        time now = millis();
        if (run_now)
            runner();
        tasks.emplace_back(now, interval_ms, runner);
    }

    void tick()
    {
        time now = millis();
        for (auto &task : tasks) {
            if (now - task.m_last_ms >= task.m_interval_ms) {
                task.m_runner();
                task.m_last_ms = now;
            }
        }
    }
};
