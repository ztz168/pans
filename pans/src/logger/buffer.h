#ifndef PANS_SRC_LOGGER_BUFFER_H
#define PANS_SRC_LOGGER_BUFFER_H

#include<algorithm>
#include<array>
#include<cstddef>
#include<cstring>
#include<streambuf>
#include<string_view>
#include <vector>


namespace pans::detail{

template<std::size_t INLINE_CAPACITY>
class InlineBuffer{
public:
    InlineBuffer()=default;
    ~InlineBuffer()=default;

    void append(const char* data, std::size_t size){
        if(size==0) return;
        if(m_overflow.empty() && m_size + size <= INLINE_CAPACITY){
            std::memcpy(m_inline.data() + m_size, data, size);
            m_size += size;
            return;
        };
        if(m_overflow.empty()){
            const std::size_t new_capacity = std::max(INLINE_CAPACITY * 2, m_size + size);
            m_overflow.reserve(new_capacity);
            m_overflow.insert(m_overflow.end(), m_inline.data(), m_inline.data() + m_size);
        }
        m_overflow.insert(m_overflow.end(), data, data + size);
        m_size = m_overflow.size();
    };
    void append(std::string_view str){
        append(str.data(), str.size());
    };
    void append(char c){
        append(&c, 1);
    };
    void clear(){};
    [[nodiscard]] const char* data() const noexcept {
        return m_overflow.empty() ? m_inline.data() : m_overflow.data();
    };
    [[nodiscard]] std::size_t size() const noexcept {
        return m_size;
    };
    [[nodiscard]] std::string_view view() const noexcept {
        return {data(), size()};
    };
private:
    //栈上缓冲区
    std::array<char, INLINE_CAPACITY> m_inline{};
    // 堆上缓冲区
    std::vector<char> m_overflow; 
    //日志有多长
    std::size_t m_size{0};
};



template<std::size_t INLINE_CAPACITY>
class SmallStreamBuffer : public std::streambuf{
public:
    explicit SmallStreamBuffer(InlineBuffer<INLINE_CAPACITY>& buffer) noexcept : m_buffer(buffer){};
    ~SmallStreamBuffer() = default;
protected:
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        if (n <= 0) return 0;
        m_buffer.append(s, static_cast<std::size_t>(n));
        return n;
    }
    int_type overflow(int_type c) override {
        if(traits_type::eq_int_type(c, traits_type::eof())) {
            return traits_type::not_eof(c);
        };
        m_buffer.append(traits_type::to_char_type(c));
        return c;
    }
private:
    SmallStreamBuffer(const SmallStreamBuffer&) = delete;
    SmallStreamBuffer& operator=(const SmallStreamBuffer&) = delete;

    InlineBuffer<INLINE_CAPACITY>& m_buffer;
};





}



#endif // PANS_SRC_LOGGER_BUFFER_CONFIG_H