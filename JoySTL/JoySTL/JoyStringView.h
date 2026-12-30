#ifndef JOYSTRINGVIEW_H
#define JOYSTRINGVIEW_H

#include "JoyString.h"

// 메모리 없는 부동산업자: 남이 소유한 문자열의 위치와 길이만 기록
// C++20, x64. 문자열을 복사하거나 할당하거나 해제하지 않음
// JoyString과 달리 널 종료 문자를 요구하지 않음
class JoyStringView
{
public:
    using value_type = char;
    using size_type = JoyUtility::size_type;
    using const_reference = const char&;
    using const_pointer = const char*;
    using const_iterator = const_pointer;

    static constexpr size_type npos = static_cast<size_type>(-1);

private:
    // 기본 생성된 빈 뷰의 data()는 nullptr일 수 있다.
    // 뷰는 메모리를 소유하지 않으므로 원본의 수명까지 보장할 수 없다.
    const_pointer _data = nullptr;
    size_type _size = 0;

    // 기존 JoyContract의 require()는 constexpr이 아니므로,
    // 위반 경로에서만 호출하여 정상적인 연산은 상수 평가를 허용한다.
    template <typename Violation>
    static constexpr void verify(bool condition) noexcept
    {
        if (!condition)
        {
            JoyUtility::require<Violation>(false);
        }
    }

    static constexpr size_type c_length(const_pointer str) noexcept;
    static constexpr int compare_bytes(const_pointer a, size_type an, const_pointer b, size_type bn) noexcept;
    constexpr const_pointer offset(size_type index) const noexcept;

public:
    constexpr JoyStringView() noexcept = default;
    constexpr JoyStringView(const_pointer str) noexcept;
    constexpr JoyStringView(const_pointer str, size_type count) noexcept;
    JoyStringView(const JoyString& str) noexcept;

    // 임시 JoyString이 세상을 떠난 뒤 뷰만 홀로 남는 참사를 차단
    // const rvalue도 별도로 차단
    JoyStringView(JoyString&&) = delete;
    JoyStringView(const JoyString&&) = delete;

    // 복사, 이동, 대입, 소멸은 컴파일러를 신뢰한다

    constexpr const_reference operator[](size_type index) const noexcept;
    constexpr const_reference at(size_type index) const noexcept;
    constexpr const_reference front() const noexcept;
    constexpr const_reference back() const noexcept;

    constexpr const_pointer data() const noexcept;
    constexpr size_type size() const noexcept;
    constexpr size_type length() const noexcept;
    constexpr bool empty() const noexcept;
    static constexpr size_type max_size() noexcept
    {
        return npos / 2;
    }

    // 문자열을 변경하는 것이 아니라 내가 바라보는 범위만 수정
    constexpr void remove_prefix(size_type count) noexcept;
    constexpr void remove_suffix(size_type count) noexcept;
    constexpr void swap(JoyStringView& other) noexcept;
    constexpr JoyStringView substr(size_type index = 0, size_type count = npos) const noexcept;

    // 호출자가 준비한 버퍼에 복사한다. 널 종료 문자는 추가 X
    constexpr size_type copy(char* dest, size_type count, size_type index = 0) const noexcept;

    constexpr size_type find(JoyStringView needle, size_type index = 0) const noexcept;
    constexpr size_type find(char value, size_type index = 0) const noexcept;
    constexpr size_type find(const_pointer str, size_type index, size_type count) const noexcept;

    constexpr size_type rfind(JoyStringView needle, size_type index = npos) const noexcept;
    constexpr size_type rfind(char value, size_type index = npos) const noexcept;
    constexpr size_type rfind(const_pointer str, size_type index, size_type count) const noexcept;

    constexpr int compare(JoyStringView other) const noexcept;
    constexpr bool starts_with(JoyStringView prefix) const noexcept;
    constexpr bool starts_with(char value) const noexcept;
    constexpr bool ends_with(JoyStringView suffix) const noexcept;
    constexpr bool ends_with(char value) const noexcept;
    constexpr bool contains(JoyStringView needle) const noexcept;
    constexpr bool contains(char value) const noexcept;

    // 소유권이 필요한 경우에만 명시적으로 복사.
    // 메모리 할당에 실패할 수 있으므로 noexcept면 안댐!
    JoyString to_string() const;

    constexpr const_iterator begin() const noexcept;
    constexpr const_iterator end() const noexcept;
    constexpr const_iterator cbegin() const noexcept;
    constexpr const_iterator cend() const noexcept;
};

constexpr bool operator==(JoyStringView a, JoyStringView b) noexcept;
constexpr bool operator<(JoyStringView a, JoyStringView b) noexcept;
constexpr bool operator>(JoyStringView a, JoyStringView b) noexcept;
constexpr bool operator<=(JoyStringView a, JoyStringView b) noexcept;
constexpr bool operator>=(JoyStringView a, JoyStringView b) noexcept;

// x64 정책: 포인터와 길이 외의 데이터는 저장하지 않는다.
static_assert(sizeof(JoyStringView) == 16, "Joy Only Loves 64-bit pointer and length. Discrimination? What Can You Do About That!");

#include "JoyStringView.inl"
#endif