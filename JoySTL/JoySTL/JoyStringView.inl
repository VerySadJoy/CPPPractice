#ifndef JOYSTRINGVIEW_INL
#define JOYSTRINGVIEW_INL

#include "JoyStringView.h"

// --------------------------------------------------------- 내부 유틸리티 시작 ---------------------------------------------------------

inline constexpr auto JoyStringView::c_length(const_pointer str) noexcept -> size_type
{
    verify<JoyUtility::NullPointer>(str != nullptr);

    size_type count = 0;
    while (str[count] != '\0')
    {
        verify<JoyUtility::LengthError>(count < max_size());
        ++count;
    }

    return count;
}
inline constexpr int JoyStringView::compare_bytes(const_pointer a, size_type an, const_pointer b, size_type bn) noexcept
{
    const size_type common = JoyUtility::min(an, bn);

    for (size_type i = 0; i < common; ++i)
    {
        // char의 signed 여부에 따라 문자열 정렬 순서가 달라지는 것을 방지
        const unsigned char x = static_cast<unsigned char>(a[i]);
        const unsigned char y = static_cast<unsigned char>(b[i]);

        if (x != y)
        {
            return x < y ? -1 : 1;
        }
    }

    return an == bn ? 0 : an < bn ? -1 : 1;
}
inline constexpr auto JoyStringView::offset(size_type index) const noexcept -> const_pointer
{
    // 빈 뷰에서 nullptr + 0 같은 표현식 자체를 만들지 않는다.
    // 호출부는 index <= _size를 보장해야 한다.
    return index == 0 ? _data : _data + index;
}

// --------------------------------------------------------- 내부 유틸리티 끝 ---------------------------------------------------------



// --------------------------------------------------------- 생성자 시작 ---------------------------------------------------------

inline constexpr JoyStringView::JoyStringView(const_pointer str) noexcept : JoyStringView(str, c_length(str))
{
}
inline constexpr JoyStringView::JoyStringView(const_pointer str, size_type count) noexcept : _data(str), _size(count)
{
    verify<JoyUtility::NullPointer>(str != nullptr || count == 0);
    verify<JoyUtility::LengthError>(count <= max_size());

    // count를 직접 받은 경우 널 종료 문자를 탐색 X
    // 호출자가 count개의 문자를 읽을 수 있는 유효한 범위를 전달 해야함
}
// JoyString의 data()가 원본 불변식을 검사한다.
// 문자열의 복사나 메모리 할당은 일어나지 않는다.
inline JoyStringView::JoyStringView(const JoyString& str) noexcept : JoyStringView(str.data(), str.size())
{
}

// --------------------------------------------------------- 생성자 끝 ---------------------------------------------------------



// --------------------------------------------------------- 원소 접근 및 상태 조회 시작 ---------------------------------------------------------

inline constexpr auto JoyStringView::operator[](size_type index) const noexcept -> const_reference
{
    verify<JoyUtility::OutOfRange>(index < _size);
    return _data[index];
}
inline constexpr auto JoyStringView::at(size_type index) const noexcept -> const_reference
{
    return (*this)[index];
}
inline constexpr auto JoyStringView::front() const noexcept -> const_reference
{
    verify<JoyUtility::EmptyContainer>(!empty());
    return _data[0];
}
inline constexpr auto JoyStringView::back() const noexcept -> const_reference
{
    verify<JoyUtility::EmptyContainer>(!empty());
    return _data[_size - 1];
}
inline constexpr auto JoyStringView::data() const noexcept -> const_pointer
{
    return _data;
}
inline constexpr auto JoyStringView::size() const noexcept -> size_type
{
    return _size;
}
inline constexpr auto JoyStringView::length() const noexcept -> size_type
{
    return _size;
}
inline constexpr bool JoyStringView::empty() const noexcept
{
    return _size == 0;
}

// --------------------------------------------------------- 원소 접근 및 상태 조회 끝 ---------------------------------------------------------



// --------------------------------------------------------- 관찰 범위 수정 시작 ---------------------------------------------------------

inline constexpr void JoyStringView::remove_prefix(size_type count) noexcept
{
    verify<JoyUtility::OutOfRange>(count <= _size);

    _data = offset(count);
    _size -= count;
}
inline constexpr void JoyStringView::remove_suffix(size_type count) noexcept
{
    verify<JoyUtility::OutOfRange>(count <= _size);
    _size -= count;
}
inline constexpr void JoyStringView::swap(JoyStringView& other) noexcept
{
    // 원본 문자열의 문자를 교환하는 게 아니라 주소와 길이만 교환한다.
    // JoyUtility::swap()을 호출하지 않아 constexpr에서도 사용 가능하다.
    JoyStringView temp = *this;
    *this = other;
    other = temp;
}
inline constexpr JoyStringView JoyStringView::substr(size_type index, size_type count) const noexcept
{
    verify<JoyUtility::OutOfRange>(index <= _size);

    // 기존 JoyString::substr()와 달리 메모리를 만들 필요가 없다.
    // 부분 문자열이 아무리 길어도 주소와 길이만 반환하므로 O(1).
    return JoyStringView(offset(index), JoyUtility::min(count, _size - index));
}
inline constexpr auto JoyStringView::copy(char* dest, size_type count, size_type index) const noexcept -> size_type
{
    verify<JoyUtility::OutOfRange>(index <= _size);

    const size_type copied = JoyUtility::min(count, _size - index);
    verify<JoyUtility::NullPointer>(dest != nullptr || copied == 0);

    if (!copied)
    {
        return 0;
    }

    const_pointer source = offset(index);
    if (dest == source)
    {
        return copied;
    }

    // 뷰의 데이터와 목적지가 겹칠 수도 있음
    // 목적지가 source 범위 안에서 시작하면 뒤에서부터 복사
    // 포인터 대소 비교나 정수 변환 없이 동등 비교만 사용하므로
    // 서로 다른 배열과 constexpr에서도 처리할 수 있다. 전체 O(copied).
    bool backward = false;
    for (size_type i = 1; i < copied; ++i)
    {
        if (dest == source + i)
        {
            backward = true;
            break;
        }
    }

    if (backward)
    {
        for (size_type i = copied; i != 0; --i)
        {
            dest[i - 1] = source[i - 1];
        }
    }
    else
    {
        for (size_type i = 0; i < copied; ++i)
        {
            dest[i] = source[i];
        }
    }

    // 널 종료 문자를 추가하지 않는다. 목적지의 수용 공간은 호출자 책임.
    return copied;
}

// --------------------------------------------------------- 관찰 범위 수정 시작 끝 ---------------------------------------------------------



// --------------------------------------------------------- 검색 및 비교 시작 ---------------------------------------------------------

inline constexpr auto JoyStringView::find(JoyStringView needle, size_type index) const noexcept -> size_type
{
    // 검색할 수 없는 위치는 계약 위반이 아니라 검색 실패.
    if (index > _size || needle._size > _size - index)
    {
        return npos;
    }

    // 빈 needle은 유효한 검색 시작 위치에서 즉시 발견된 것으로 취급한다.
    if (needle.empty())
    {
        return index;
    }

    const size_type last = _size - needle._size;
    for (size_type i = index; i <= last; ++i)
    {
        if (compare_bytes(_data + i, needle._size, needle._data, needle._size) == 0)
        {
            return i;
        }
    }

    return npos;
}
inline constexpr auto JoyStringView::find(char value, size_type index) const noexcept -> size_type
{
    return find(JoyStringView(&value, 1), index);
}
inline constexpr auto JoyStringView::find(const_pointer str, size_type index, size_type count) const noexcept -> size_type
{
    return find(JoyStringView(str, count), index);
}
inline constexpr auto JoyStringView::rfind(JoyStringView needle, size_type index) const noexcept -> size_type
{
    if (needle._size > _size)
    {
        return npos;
    }

    size_type i = JoyUtility::min(index, _size - needle._size);

    if (needle.empty())
    {
        return i;
    }

    // size_type은 unsigned이므로 i >= 0 같은 조건은 사용하면 안 됨
    // i == 0에서 마지막 비교를 수행한 뒤 명시적으로 종료
    for (;; --i)
    {
        if (compare_bytes(_data + i, needle._size, needle._data, needle._size) == 0)
        {
            return i;
        }

        if (i == 0)
        {
            return npos;
        }
    }
}
inline constexpr auto JoyStringView::rfind(char value, size_type index) const noexcept -> size_type
{
    return rfind(JoyStringView(&value, 1), index);
}
inline constexpr auto JoyStringView::rfind(const_pointer str, size_type index, size_type count) const noexcept -> size_type
{
    return rfind(JoyStringView(str, count), index);
}
inline constexpr int JoyStringView::compare(JoyStringView other) const noexcept
{
    return compare_bytes(_data, _size, other._data, other._size);
}
inline constexpr bool JoyStringView::starts_with(JoyStringView prefix) const noexcept
{
    return prefix._size <= _size &&
        compare_bytes(_data, prefix._size, prefix._data, prefix._size) == 0;
}
inline constexpr bool JoyStringView::starts_with(char value) const noexcept
{
    return !empty() && _data[0] == value;
}
inline constexpr bool JoyStringView::ends_with(JoyStringView suffix) const noexcept
{
    return suffix._size <= _size && compare_bytes(offset(_size - suffix._size), suffix._size, suffix._data, suffix._size) == 0;
}
inline constexpr bool JoyStringView::ends_with(char value) const noexcept
{
    return !empty() && _data[_size - 1] == value;
}
inline constexpr bool JoyStringView::contains(JoyStringView needle) const noexcept
{
    return find(needle) != npos;
}
inline constexpr bool JoyStringView::contains(char value) const noexcept
{
    return find(value) != npos;
}
inline JoyString JoyStringView::to_string() const
{
    // c_length()를 호출하지 않으므로 부분 문자열의 끝을 넘어 읽지 않는다.
    return JoyString(_data, _size);
}

// --------------------------------------------------------- 검색 및 비교 끝 ---------------------------------------------------------



// --------------------------------------------------------- 반복자 및 연산자 시작 ---------------------------------------------------------

inline constexpr auto JoyStringView::begin() const noexcept -> const_iterator
{
    return _data;
}
inline constexpr auto JoyStringView::end() const noexcept -> const_iterator
{
    return offset(_size);
}
inline constexpr auto JoyStringView::cbegin() const noexcept -> const_iterator
{
    return begin();
}
inline constexpr auto JoyStringView::cend() const noexcept -> const_iterator
{
    return end();
}
inline constexpr bool operator==(JoyStringView a, JoyStringView b) noexcept
{
    return a.compare(b) == 0;
}
inline constexpr bool operator<(JoyStringView a, JoyStringView b) noexcept
{
    return a.compare(b) < 0;
}
inline constexpr bool operator>(JoyStringView a, JoyStringView b) noexcept
{
    return b < a;
}
inline constexpr bool operator<=(JoyStringView a, JoyStringView b) noexcept
{
    return !(b < a);
}
inline constexpr bool operator>=(JoyStringView a, JoyStringView b) noexcept
{
    return !(a < b);
}

// --------------------------------------------------------- 반복자 및 연산자 끝 ---------------------------------------------------------

#endif