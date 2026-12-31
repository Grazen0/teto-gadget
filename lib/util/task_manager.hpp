#pragma once
#include "inplace_vector.hpp"
#include <Arduino.h>
#include <cstddef>
#include <utility>
#include <variant>

template<std::size_t MAX_TASKS>
class task_manager {
public:
    using time = unsigned long;
    using runner_fn = void (*)();

private:
    enum class tick_result : uint8_t {
        NONE,
        DELETE,
    };

    class task {
    public:
        struct one_shot {
            time m_deadline;
            runner_fn m_runner;

            one_shot(time now, time delay, runner_fn runner)
                : m_deadline{now + delay},
                  m_runner{runner}
            {
            }

            tick_result tick(time t)
            {
                if (t < m_deadline)
                    return tick_result::NONE;

                m_runner();
                return tick_result::DELETE;
            }
        };

        struct periodic {
            time m_last;
            time m_period;
            runner_fn m_runner;

            periodic(time now, time period, runner_fn runner)
                : m_last{now},
                  m_period{period},
                  m_runner{runner}
            {
            }

            tick_result tick(time t)
            {
                if (t - m_last < m_period)
                    return tick_result::NONE;

                m_runner();
                m_last = t;
                return tick_result::NONE;
            }
        };

        using value_type = std::variant<one_shot, periodic>;

    private:
        value_type m_value;

    public:
        explicit task(value_type value)
            : m_value{std::move(value)}
        {
        }

        decltype(auto) tick(time t)
        {
            return std::visit([&](auto &v) { return v.tick(t); }, m_value);
        }
    };

    inplace_vector<task, MAX_TASKS> tasks{};

public:
    void add_oneshot(time delay, runner_fn runner)
    {
        time now = millis();
        tasks.emplace_back(typename task::one_shot{now, delay, runner});
    }

    void add_periodic(time period, runner_fn runner, bool run_now = false)
    {
        time now = millis();
        if (run_now)
            runner();

        tasks.emplace_back(typename task::periodic{now, period, runner});
    }

    void tick()
    {
        time now = millis();

        for (std::size_t i = 0; i < tasks.size(); ++i) {
            tick_result res = tasks[i].tick(now);

            switch (res) {
                case tick_result::NONE:
                    break;
                case tick_result::DELETE:
                    std::swap(tasks[i], tasks.back());
                    tasks.pop_back();
                    --i;
                    break;
            }
        }
    }
};
