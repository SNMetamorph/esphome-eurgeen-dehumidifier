#pragma once
#include "esphome/core/optional.h"
#include "esphome/core/string_ref.h"
#include <stdint.h>

namespace esphome::eurgeen_dehumidifier {

template<class K, class V, const uint32_t N>
class FixedMap
{
public:
    struct Pair {
        K key;
        V value;
    };

    FixedMap() : m_data{}, m_size(0) {}

    constexpr uint32_t size() const noexcept { return m_size; }
    constexpr uint32_t capacity() const noexcept { return N; }
    constexpr bool empty() const noexcept { return m_size == 0; }
    constexpr bool full() const noexcept { return m_size >= N; }

    void clear() noexcept { m_size = 0; }
    bool insert(const K &key, const V &value)
    {
        for (uint32_t i = 0; i < m_size; ++i)
        {
            if (m_data[i].key == key)
            {
                m_data[i].value = value;
                return true;
            }
        }
        if (m_size < N)
        {
            m_data[m_size++] = {key, value};
            return true;
        }
        return false;
    }

    optional<V> get(const K &key) const
    {
        for (uint32_t i = 0; i < m_size; ++i)
        {
            if (m_data[i].key == key)
            {
                return m_data[i].value;
            }
        }
        return nullopt;
    }

    V *find(const K &key) noexcept
    {
        for (uint32_t i = 0; i < m_size; ++i)
        {
            if (m_data[i].key == key)
            {
                return &m_data[i].value;
            }
        }
        return nullptr;
    }

    const V *find(const K &key) const noexcept
    {
        for (uint32_t i = 0; i < m_size; ++i)
        {
            if (m_data[i].key == key)
            {
                return &m_data[i].value;
            }
        }
        return nullptr;
    }

    bool contains(const K &key) const noexcept
    {
        return find(key) != nullptr;
    }

    V& operator[](const K &key)
    {
        V *ptr = find(key);
        if (ptr != nullptr)
        {
            return *ptr;
        }
        if (m_size < N)
        {
            m_data[m_size] = {key, V{}};
            return m_data[m_size++].value;
        }
        return m_data[N - 1].value; // fallback to last element
    }

    Pair *begin() noexcept { return m_data; }
    const Pair *begin() const noexcept { return m_data; }
    Pair *end() noexcept { return m_data + m_size; }
    const Pair *end() const noexcept { return m_data + m_size; }

private:
    Pair m_data[N];
    uint32_t m_size = 0;
};

} // esphome::eurgeen_dehumidifier
