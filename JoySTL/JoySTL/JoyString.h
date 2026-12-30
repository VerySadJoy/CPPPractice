#ifndef JOYSTRING_H
#define JOYSTRING_H

#include "JoyUtility.h"

// char 전용 문자열. T마다 다시 건축할 필요가 없으니 템플릿은 없다.
// std::string도 한 줄이면 되는 것을... 이 얼마나 즐거운 삽질인가.
// C++ 20이라고 가정합니다. x64만 가정합니다.
// 나는 이 모든 코드를 단 한줄로 압축할 수 있는 경이로운 증명을 찾았으나 여백이 좁아 적지 않는다
class JoyString
{
public:
    using value_type = char;
    using size_type = JoyUtility::size_type;
    using reference = char&;
    using const_reference = const char&;
    using pointer = char*;
    using const_pointer = const char*;

    static constexpr size_type npos = static_cast<size_type>(-1);
    static constexpr size_type small_capacity = 23;

private:
    // 짧은 문자열과 힙 정보는 동시에 쓰지 않으니 같은 공간을 씀
    struct Large
    {
        pointer data;
        size_type capacity;
    };

    union
    {
        char _small[small_capacity + 1] = {};
        Large _large;
    };

    // max_size()가 최상위 비트를 비워두므로 저장 방식 표시용으로 씀
    size_type _size : 63 = 0;
    size_type _heap : 1 = 0;

    pointer buffer() noexcept;
    const_pointer buffer() const noexcept;
    JoyString& replace_unchecked(size_type index, size_type count, const_pointer str, size_type str_count, size_type offset);
    void resize_unchecked(size_type new_size, char value);
    static JoyString join(const_pointer a, size_type an, const_pointer b, size_type bn);
    friend JoyString operator+(const JoyString& a, const JoyString& b);
    friend JoyString operator+(const JoyString& a, const char* b);
    friend JoyString operator+(const char* a, const JoyString& b);
    friend JoyString operator+(const JoyString& a, char b);
    friend JoyString operator+(char a, const JoyString& b);

    bool is_small() const noexcept;
    void reset() noexcept;
    void take(JoyString& other) noexcept;
    void reallocate(size_type capacity);
    void adopt(pointer buffer, size_type new_size, size_type new_capacity) noexcept;

    static size_type c_length(const_pointer str) noexcept;
    static void fill_bytes(pointer dest, size_type count, char value) noexcept;
    static int compare_bytes(const_pointer a, size_type an, const_pointer b, size_type bn) noexcept;
    size_type source_offset(const_pointer source, size_type count) const noexcept;

    size_type source_length(const_pointer str) const noexcept;

    // 불변식 체크용 분탕을 치는 호출부는 죽이겠어
    void check_invariant() const noexcept;

public:
    JoyString() noexcept = default;
    JoyString(const_pointer str);
    JoyString(const_pointer str, size_type count);
    JoyString(size_type count, char value);
    JoyString(const JoyString& other);
    JoyString(JoyString&& other) noexcept;
    ~JoyString() noexcept;

    JoyString& operator=(const JoyString& other);
    JoyString& operator=(JoyString&& other) noexcept;
    JoyString& operator=(const_pointer str);
    JoyString& operator=(char value) noexcept;

    reference operator[](size_type index) noexcept;
    const_reference operator[](size_type index) const noexcept;
    reference at(size_type index) noexcept;
    const_reference at(size_type index) const noexcept;
    reference front() noexcept;
    const_reference front() const noexcept;
    reference back() noexcept;
    const_reference back() const noexcept;

    pointer data() noexcept;
    const_pointer data() const noexcept;
    const_pointer c_str() const noexcept;
    size_type size() const noexcept;
    size_type length() const noexcept;
    size_type capacity() const noexcept;
    bool empty() const noexcept;
    static constexpr size_type max_size() noexcept { return npos / 2 - 1; }

    void reserve(size_type new_capacity);
    void shrink_to_fit();
    void clear() noexcept;
    void resize(size_type new_size, char value = '\0');
    void push_back(char value);
    void pop_back() noexcept;

    JoyString& assign(const_pointer str, size_type count);
    JoyString& assign(const_pointer str);
    JoyString& assign(const JoyString& other);
    JoyString& append(const_pointer str, size_type count);
    JoyString& append(const_pointer str);
    JoyString& append(const JoyString& other);
    JoyString& append(size_type count, char value);

    JoyString& insert(size_type index, const_pointer str, size_type count);
    JoyString& insert(size_type index, const_pointer str);
    JoyString& insert(size_type index, const JoyString& other);
    JoyString& insert(size_type index, char value);
    JoyString& erase(size_type index = 0, size_type count = npos) noexcept;
    JoyString& replace(size_type index, size_type count, const_pointer str, size_type str_count);
    JoyString& replace(size_type index, size_type count, const_pointer str);
    JoyString& replace(size_type index, size_type count, const JoyString& other);

    JoyString& operator+=(const JoyString& other);
    JoyString& operator+=(const_pointer str);
    JoyString& operator+=(char value);

    JoyString substr(size_type index = 0, size_type count = npos) const;
    size_type find(const_pointer str, size_type index, size_type count) const noexcept;
    size_type find(const_pointer str, size_type index = 0) const noexcept;
    size_type find(const JoyString& other, size_type index = 0) const noexcept;
    size_type find(char value, size_type index = 0) const noexcept;
    size_type rfind(const JoyString& other, size_type index = npos) const noexcept;
    size_type rfind(const_pointer str, size_type index = npos) const noexcept;
    size_type rfind(char value, size_type index = npos) const noexcept;

    int compare(const JoyString& other) const noexcept;
    int compare(const_pointer str) const noexcept;
    bool starts_with(const JoyString& other) const noexcept;
    bool ends_with(const JoyString& other) const noexcept;
    bool starts_with(const_pointer str) const noexcept;
    bool ends_with(const_pointer str) const noexcept;
    bool contains(const JoyString& other) const noexcept;
    bool contains(const_pointer str) const noexcept;
    bool contains(char value) const noexcept;

    void swap(JoyString& other) noexcept;

    pointer begin() noexcept;
    pointer end() noexcept;
    const_pointer begin() const noexcept;
    const_pointer end() const noexcept;
    const_pointer cbegin() const noexcept;
    const_pointer cend() const noexcept;
};

bool operator==(const JoyString& a, const JoyString& b) noexcept;
bool operator==(const JoyString& a, const char* b) noexcept;
bool operator<(const JoyString& a, const JoyString& b) noexcept;
bool operator>(const JoyString& a, const JoyString& b) noexcept;
bool operator<=(const JoyString& a, const JoyString& b) noexcept;
bool operator>=(const JoyString& a, const JoyString& b) noexcept;

JoyString operator+(const JoyString& a, const JoyString& b);
JoyString operator+(JoyString&& a, const JoyString& b);
JoyString operator+(const JoyString& a, const char* b);
JoyString operator+(JoyString&& a, const char* b);
JoyString operator+(const char* a, const JoyString& b);
JoyString operator+(const JoyString& a, char b);
JoyString operator+(JoyString&& a, char b);
JoyString operator+(char a, const JoyString& b);

namespace JoyUtility::Detail
{
    template <> inline constexpr bool owns_buffer<JoyString> = true;
}

#include "JoyString.inl"
#endif
