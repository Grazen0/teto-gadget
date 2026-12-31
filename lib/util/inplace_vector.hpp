#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory>

template<typename T, std::size_t N>
class inplace_vector {
private:
    alignas(T) std::byte m_data[sizeof(T) * N];
    std::size_t m_size = 0;

public:
    using value_type = T;
    using iterator = T *;

    inplace_vector() = default;
    inplace_vector(const inplace_vector &) = delete;
    inplace_vector &operator=(const inplace_vector &) = delete;

    constexpr ~inplace_vector()
    {
        clear();
    }

    inplace_vector(inplace_vector &&) = delete;
    inplace_vector &operator=(inplace_vector &&) = delete;

    constexpr T *data() noexcept
    {
        return reinterpret_cast<T *>(m_data);
    }

    constexpr const T *data() const noexcept
    {
        return reinterpret_cast<const T *>(m_data);
    }

    constexpr void push_back(T value)
    {
        assert(m_size < N);
        std::construct_at(&data()[m_size], std::move(value));
        ++m_size;
    }

    template<typename... Args>
    constexpr void emplace_back(Args &&...args)
    {
        assert(m_size < N);
        std::construct_at(&data()[m_size++], std::forward<Args>(args)...);
    }

    constexpr void pop_back()
    {
        assert(m_size > 0);
        std::destroy_at(&data()[--m_size]);
    }

    constexpr void clear()
    {
        while (m_size > 0)
            std::destroy_at(&data()[--m_size]);

        m_size = 0;
    }

    constexpr std::size_t size() const
    {
        return m_size;
    }

    constexpr bool empty() const
    {
        return m_size == 0;
    }

    constexpr bool full() const
    {
        return m_size == N;
    }

    constexpr T &operator[](std::size_t idx)
    {
        assert(idx < m_size);
        return data()[idx];
    }

    constexpr const T &operator[](std::size_t idx) const
    {
        assert(idx < m_size);
        return data()[idx];
    }

    constexpr T &front()
    {
        assert(m_size > 0);
        return data()[0];
    }

    constexpr const T &front() const
    {
        assert(m_size > 0);
        return data()[0];
    }

    constexpr T &back()
    {
        assert(m_size > 0);
        return data()[m_size - 1];
    }

    constexpr const T &back() const
    {
        assert(m_size > 0);
        return data()[m_size - 1];
    }

    constexpr std::size_t capacity() const
    {
        return N;
    }

    constexpr iterator begin()
    {
        return data();
    }

    constexpr iterator end()
    {
        return data() + m_size;
    }
};
