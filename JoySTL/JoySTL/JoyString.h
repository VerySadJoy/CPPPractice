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
    // 불변식: _data != nullptr, _size <= _capacity, _data[_size] == '\0'
    // 안 지키면 죽여버리겠어! 키야아아아아악! 감히 이 몸의 권위에 도전하지 마!
    char _small[small_capacity + 1] = {};
    pointer _data = _small;
    size_type _size = 0;
    // capacity에는 \0 <- 이거 이름 머더라 아무튼 이거 미포함
    size_type _capacity = small_capacity;

    bool is_small() const noexcept;
    void reset() noexcept;
    void take(JoyString& other) noexcept;
    void reallocate(size_type capacity);
    void adopt(pointer buffer, size_type new_size, size_type new_capacity) noexcept;

    static size_type c_length(const_pointer str) noexcept;
    static void copy_bytes(pointer dest, const_pointer src, size_type count) noexcept;
    static void move_bytes(pointer dest, const_pointer src, size_type count) noexcept;
    static void fill_bytes(pointer dest, size_type count, char value) noexcept;
    static int compare_bytes(const_pointer a, size_type an, const_pointer b, size_type bn) noexcept;
    bool aliases(const_pointer source) const noexcept;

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

JoyString operator+(JoyString a, const JoyString& b);
JoyString operator+(JoyString a, const char* b);
JoyString operator+(const char* a, const JoyString& b);
JoyString operator+(JoyString a, char b);
JoyString operator+(char a, const JoyString& b);

#include "JoyString.inl"
#endif