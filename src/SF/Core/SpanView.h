#pragma once

namespace SF {
template<typename T>
struct SpanView
{
private:
    T*       m_Data;
    uint32_t m_Count;

public:
    SpanView(T* data, uint32_t count) : m_Data(data), m_Count(count) {}

    T&       operator[](uint32_t i)       { return m_Data[i]; }
    const T& operator[](uint32_t i) const { return m_Data[i]; }
    uint32_t Size()                 const { return m_Count; }
    T*       begin()                      { return m_Data; }
    T*       end()                        { return m_Data + m_Count; }
    const T* begin()                const { return m_Data; }
    const T* end()                  const { return m_Data + m_Count; }
};

} // namespace SF
