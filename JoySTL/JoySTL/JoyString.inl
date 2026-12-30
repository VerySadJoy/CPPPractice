#ifndef JOYSTRING_INL
#define JOYSTRING_INL

#include "JoyString.h"
// using JoyString = std::string;

// --------------------------------------------------------- 내부 메모리 공사 ---------------------------------------------------------

inline auto JoyString::buffer() noexcept -> pointer
{
    return is_small() ? _small : _large.data;
}
inline auto JoyString::buffer() const noexcept -> const_pointer
{
    return is_small() ? _small : _large.data;
}
inline bool JoyString::is_small() const noexcept
{
    return !_heap;
}
inline void JoyString::reset() noexcept
{
    _small[0] = '\0';
    _size = 0;
    _heap = 0;
}
inline void JoyString::take(JoyString& other) noexcept
{
    other.check_invariant();
    if (other.is_small())
    {
        JoyUtility::copy_bytes(_small, other._small, other._size + 1);
    }
    else
    {
        ::new (JoyUtility::Placement{}, &_large) Large(other._large);
        _heap = 1;
    }
    _size = other._size;
    other.reset();
}
inline void JoyString::adopt(pointer fresh, size_type new_size, size_type new_capacity) noexcept
{
    if (!is_small())
    {
        delete[] _large.data;
    }
    ::new (JoyUtility::Placement{}, &_large) Large{ fresh, new_capacity };
    _heap = 1;
    _size = new_size;
}
inline void JoyString::reallocate(size_type capacity)
{
    JoyUtility::require<JoyUtility::LengthError>(capacity <= max_size());
    JoyUtility::require<JoyUtility::InvariantViolation>(capacity >= _size);

    if (capacity <= small_capacity)
    {
        if (!is_small())
        {
            // 인라인 버퍼를 활성화하면 힙 주소가 덮이므로 먼저 저장함
            pointer old = _large.data;
            _small[0] = '\0';
            JoyUtility::copy_bytes(_small, old, _size + 1);
            _heap = 0;
            delete[] old;
        }
        return;
    }
    if (capacity == this->capacity())
    {
        return;
    }

    // 아무 문자도 예외를 던지지 않는다. new만 성공하면 나머지는 평화롭다.
    // new char[]는 메모리 할당 실패 시 예외를 던질 수 있어서 noexcept 못 붙이는 중
    pointer fresh = new char[capacity + 1];
    JoyUtility::copy_bytes(fresh, buffer(), _size + 1);
    adopt(fresh, _size, capacity);
}
inline auto JoyString::c_length(const_pointer str) noexcept -> size_type
{
    JoyUtility::require<JoyUtility::NullPointer>(str != nullptr);

    size_type count = 0;

    while (str[count] != '\0')
    {
        JoyUtility::require<JoyUtility::LengthError>(count < max_size());
        ++count;
    }

    return count;
}
inline void JoyString::fill_bytes(pointer dest, size_type count, char value) noexcept
{
    for (size_type i = 0; i < count; ++i)
    {
        dest[i] = value;
    }
}
inline int JoyString::compare_bytes(const_pointer a, size_type an, const_pointer b, size_type bn) noexcept
{
    const size_type common = JoyUtility::min(an, bn);
    for (size_type i = 0; i < common; ++i)
    {
        const unsigned char x = static_cast<unsigned char>(a[i]);
        const unsigned char y = static_cast<unsigned char>(b[i]);
        if (x != y)
        {
            return x < y ? -1 : 1;
        }
    }
    return an == bn ? 0 : an < bn ? -1 : 1;
}
// x64의 평탄한 주소 공간을 전제
inline auto JoyString::source_offset(const_pointer source, size_type count) const noexcept -> size_type
{
    JoyUtility::require<JoyUtility::NullPointer>(source != nullptr || count == 0);
    if (!count)
    {
        return npos;
    }

    const size_type base = reinterpret_cast<size_type>(buffer());
    const size_type address = reinterpret_cast<size_type>(source);
    if (address < base || address - base > capacity())
    {
        return npos;
    }

    // 여유 공간은 초기화가 보장되지 않으니 끝의 널 문자까지만 읽게 함
    const size_type offset = address - base;
    JoyUtility::require<JoyUtility::OutOfRange>(offset <= _size && count <= _size + 1 - offset);
    return offset;
}
inline auto JoyString::source_length(const_pointer str) const noexcept -> size_type
{
    source_offset(str, 1);
    return c_length(str);
}

// --------------------------------------------------------- 내부 메모리 공사 끝 ---------------------------------------------------------



// --------------------------------------------------------- 생성자와 칭구들 시작 ---------------------------------------------------------

inline JoyString::JoyString(const_pointer str) : JoyString(str, c_length(str))
{
}
inline JoyString::JoyString(const_pointer str, size_type count) : JoyString()
{
    JoyUtility::require<JoyUtility::NullPointer>(str != nullptr || count == 0);
    reserve(count);
    JoyUtility::copy_bytes(buffer(), str, count);
    _size = count;
    buffer()[_size] = '\0';
}
inline JoyString::JoyString(size_type count, char value) : JoyString()
{
    resize(count, value);
}
// 이미 data()에 불변식 검사를 구현해서 buffer()에 직접 접근할 이유 X
inline JoyString::JoyString(const JoyString& other) : JoyString(other.data(), other.size())
{
}
inline JoyString::JoyString(JoyString&& other) noexcept : JoyString()
{
    take(other);
}
inline JoyString::~JoyString() noexcept
{
    if (!is_small())
    {
        delete[] buffer();
    }
}
inline JoyString& JoyString::operator=(const JoyString& other)
{
    if (this != &other)
    {
        assign(other);
    }
    return *this;
}
inline JoyString& JoyString::operator=(JoyString&& other) noexcept
{
    check_invariant();
    other.check_invariant();

    if (this != &other)
    {
        if (!is_small())
        {
            delete[] buffer();
        }
        reset();
        take(other);
    }
    return *this;
}
inline JoyString& JoyString::operator=(const_pointer str)
{
    return assign(str);
}
inline JoyString& JoyString::operator=(char value) noexcept
{
    check_invariant();

    buffer()[0] = value;
    buffer()[1] = '\0';
    _size = 1;

    return *this;
}

// --------------------------------------------------------- 생성자와 칭구들 끝 ---------------------------------------------------------



// --------------------------------------------------------- 원소 접근 및 용량 시작 ---------------------------------------------------------

// 가변 포인터를 외부에 노출했기 때문에 클래스 내부에서 불변식을 완전히 강제할 수 없는 문제 해결용 검사
// 이미 해제된 포인터나 실제 할당 크기까지 검증은 뭐 알빠노!
inline void JoyString::check_invariant() const noexcept
{
    if (is_small())
    {
        JoyUtility::require<JoyUtility::InvariantViolation>(_size <= small_capacity);
    }
    else
    {
        JoyUtility::require<JoyUtility::InvariantViolation>(_large.data != nullptr);
        JoyUtility::require<JoyUtility::InvariantViolation>(_large.capacity > small_capacity && _large.capacity <= max_size());
        JoyUtility::require<JoyUtility::InvariantViolation>(_size <= _large.capacity);
    }

    // 크기와 용량 검사 이후에 메모리를 참조
    JoyUtility::require<JoyUtility::InvariantViolation>(buffer()[_size] == '\0');
}
// std::string과 달리 JoyString은 index == size()인 경우에도 접근을 금지
// \0을 일반 원소로 취급하지 않겠다는 의도
inline auto JoyString::operator[](size_type index) noexcept -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return buffer()[index];
}
inline auto JoyString::operator[](size_type index) const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return buffer()[index];
}
inline auto JoyString::at(size_type index) noexcept -> reference
{
    return (*this)[index];
}
inline auto JoyString::at(size_type index) const noexcept -> const_reference
{
    return (*this)[index];
}
inline auto JoyString::front() noexcept -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return buffer()[0];
}
inline auto JoyString::front() const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return buffer()[0];
}
inline auto JoyString::back() noexcept -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return buffer()[_size - 1];
}

inline auto JoyString::back() const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return buffer()[_size - 1];
}
inline auto JoyString::data() noexcept -> pointer
{
    check_invariant();
    return buffer();
}
inline auto JoyString::data() const noexcept -> const_pointer
{
    check_invariant();
    return buffer();
}
inline auto JoyString::c_str() const noexcept -> const_pointer
{
    check_invariant();
    return buffer();
}
inline auto JoyString::size() const noexcept -> size_type
{
    return _size;
}
inline auto JoyString::length() const noexcept -> size_type 
{
    return _size;
}
inline auto JoyString::capacity() const noexcept -> size_type
{
    return is_small() ? small_capacity : _large.capacity;
}
inline bool JoyString::empty() const noexcept
{
    return _size == 0;
}
inline void JoyString::reserve(size_type capacity)
{
    check_invariant();

    JoyUtility::require<JoyUtility::LengthError>(capacity <= max_size());

    if (capacity > this->capacity())
    {
        reallocate(capacity);
    }
}
inline void JoyString::shrink_to_fit()
{
    check_invariant();
    reallocate(_size);
}
inline void JoyString::clear() noexcept
{
    check_invariant();
    _size = 0;
    buffer()[0] = '\0';
}
inline void JoyString::resize(size_type new_size, char value)
{
    check_invariant();

    JoyUtility::require<JoyUtility::LengthError>(new_size <= max_size());
    resize_unchecked(new_size, value);
}
inline void JoyString::resize_unchecked(size_type new_size, char value)
{
    if (new_size > _size)
    {
        if (new_size > capacity())
        {
            reallocate(JoyUtility::growth_for(capacity(), new_size, max_size()));
        }
        fill_bytes(buffer() + _size, new_size - _size, value);
    }
    _size = new_size;
    buffer()[_size] = '\0';
}
inline void JoyString::push_back(char value)
{
    check_invariant();
    if (_size == capacity())
    {
        JoyUtility::require<JoyUtility::LengthError>(_size < max_size());
        reallocate(JoyUtility::growth_for(capacity(), _size + 1, max_size()));
    }
    pointer dest = buffer();
    dest[_size++] = value;
    dest[_size] = '\0';
}
inline void JoyString::pop_back() noexcept
{
    check_invariant();

    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    buffer()[--_size] = '\0';
}

// --------------------------------------------------------- 원소 접근 및 용량 끝 ---------------------------------------------------------



// --------------------------------------------------------- 문자열 편집 시작 ---------------------------------------------------------

inline JoyString& JoyString::replace(size_type index, size_type count, const_pointer str, size_type str_count)
{
    check_invariant();

    JoyUtility::require<JoyUtility::OutOfRange>(index <= _size);
    return replace_unchecked(index, count, str, str_count, source_offset(str, str_count));
}
// 입력 범위 확인이 끝난 뒤엔 같은 검사를 반복할 필요 없음
inline JoyString& JoyString::replace_unchecked(size_type index, size_type count, const_pointer str, size_type str_count, size_type offset)
{
    const size_type removed = JoyUtility::min(count, _size - index);
    const size_type retained = _size - removed;
    JoyUtility::require<JoyUtility::LengthError>(str_count <= max_size() - retained);
    const size_type new_size = retained + str_count;
    const size_type tail = index + removed;
    const size_type tail_count = _size - tail + 1; // NUL도 같이 이사.

    if (new_size > capacity())
    {
        const size_type new_capacity = JoyUtility::growth_for(capacity(), new_size, max_size());
        pointer fresh = new char[new_capacity + 1];

        // 이전 버퍼는 아직 살아 있으므로 str이 나 자신을 가리켜도 OK.
        JoyUtility::copy_bytes(fresh, buffer(), index);
        JoyUtility::copy_bytes(fresh + index, str, str_count);
        JoyUtility::copy_bytes(fresh + index + str_count, buffer() + tail, tail_count);
        adopt(fresh, new_size, new_capacity);
        return *this;
    }

    if (str_count <= removed)
    {
        // 줄이거나 동일 크기라면 삽입 대상부터 복사해도 tail은 손상되지 않는다.
        JoyUtility::move_bytes(buffer() + index, str, str_count);
        JoyUtility::move_bytes(buffer() + index + str_count, buffer() + tail, tail_count);
    }
    else if (tail == _size)
    {
        // 뒤에 붙이는 경우에는 source가 NUL을 포함하더라도 먼저 복사하고
        // 마지막에 새로운 NUL을 써주면 된다.
        JoyUtility::move_bytes(buffer() + index, str, str_count);
    }
    else
    {
        JoyUtility::move_bytes(buffer() + index + str_count, buffer() + tail, tail_count);
        if (offset == npos)
        {
            JoyUtility::copy_bytes(buffer() + index, str, str_count);
        }
        else
        {
            // 꼬리와 함께 밀린 부분만 새 위치에서 읽으면 임시 문자열이 필요 없음
            const size_type prefix = offset < tail ? JoyUtility::min(tail - offset, str_count) : 0;
            JoyUtility::move_bytes(buffer() + index, str, prefix);
            if (prefix < str_count)
            {
                const size_type shifted = offset + prefix + (str_count - removed);
                JoyUtility::copy_bytes(buffer() + index + prefix, buffer() + shifted, str_count - prefix);
            }
        }
    }

    _size = new_size;
    buffer()[_size] = '\0';
    return *this;
}
inline JoyString& JoyString::replace(size_type i, size_type n, const_pointer str)
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(i <= _size);
    const size_type offset = source_offset(str, 1);
    return replace_unchecked(i, n, str, c_length(str), offset);
}
inline JoyString& JoyString::replace(size_type i, size_type n, const JoyString& other)
{
    return replace(i, n, other.data(), other.size());
}
inline JoyString& JoyString::assign(const_pointer str, size_type n)
{
    return replace(0, _size, str, n);
}
// str이 자신의 버퍼를 가리키고 있고 널 종료 문자가 훼손돼 있다면
// 불변식 검사에 도달하기 전에 c_length()가 메모리 범위를 벗어날 수 있어서 사전 검사
inline JoyString& JoyString::assign(const_pointer str)
{
    return replace(0, _size, str);
}
// 불변 검사는 data()가 함
inline JoyString& JoyString::assign(const JoyString& other)
{
    return assign(other.data(), other.size());
}
inline JoyString& JoyString::append(const_pointer str, size_type n)
{
    return replace(_size, 0, str, n);
}
inline JoyString& JoyString::append(const_pointer str)
{
    return replace(_size, 0, str);
}
inline JoyString& JoyString::append(const JoyString& other)
{
    return append(other.data(), other.size());
}
inline JoyString& JoyString::append(size_type count, char value)
{
    check_invariant();

    // 더하기 전에 남은 길이부터 검사해야 오버플로가 안 남
    JoyUtility::require<JoyUtility::LengthError>(count <= max_size() - _size);
    resize_unchecked(_size + count, value);
    return *this;
}
inline JoyString& JoyString::insert(size_type index, const_pointer str, size_type n)
{
    return replace(index, 0, str, n);
}
inline JoyString& JoyString::insert(size_type index, const_pointer str)
{
    return replace(index, 0, str);
}
inline JoyString& JoyString::insert(size_type index, const JoyString& other)
{
    return insert(index, other.data(), other.size());
}
inline JoyString& JoyString::insert(size_type index, char value)
{
    return insert(index, &value, 1);
}
// 문자열의 크기를 감소시키거나 유지하기만 하므로 재할당이나 임시 스냅샷 생성이 발생하지 않음
// 따라서 noexcept 가능
inline JoyString& JoyString::erase(size_type index, size_type count) noexcept
{
    return replace(index, count, nullptr, 0);
}
inline JoyString& JoyString::operator+=(const JoyString& other)
{
    return append(other);
}
inline JoyString& JoyString::operator+=(const_pointer str)
{
    return append(str);
}
inline JoyString& JoyString::operator+=(char value)
{
    push_back(value); return *this;
}

// ---------------------------- 검색 / 비교 ----------------------------

inline JoyString JoyString::substr(size_type index, size_type count) const
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index <= _size);

    return JoyString(buffer() + index, JoyUtility::min(count, _size - index));
}
inline auto JoyString::find(const_pointer str, size_type index, size_type count) const noexcept -> size_type
{
    check_invariant();
    source_offset(str, count);
    return JoyUtility::find_bytes(buffer(), _size, str, count, index);
}
inline auto JoyString::find(const_pointer str, size_type i) const noexcept -> size_type
{
    check_invariant();
    return JoyUtility::find_bytes(buffer(), _size, str, source_length(str), i);
}
inline auto JoyString::find(const JoyString& other, size_type i) const noexcept -> size_type
{
    return find(other.data(), i, other.size());
}
inline auto JoyString::find(char value, size_type i) const noexcept -> size_type
{
    return find(&value, i, 1);
}
inline auto JoyString::rfind(const JoyString& other, size_type index) const noexcept -> size_type
{
    check_invariant();
    other.check_invariant();

    return JoyUtility::rfind_bytes(buffer(), _size, other.buffer(), other._size, index);
}
inline auto JoyString::rfind(const_pointer str, size_type index) const noexcept -> size_type
{
    check_invariant();

    return JoyUtility::rfind_bytes(buffer(), _size, str, source_length(str), index);
}
inline auto JoyString::rfind(char value, size_type index) const noexcept -> size_type
{
    check_invariant();

    return JoyUtility::rfind_bytes(buffer(), _size, &value, 1, index);
}
inline int JoyString::compare(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return compare_bytes(buffer(), _size, other.buffer(), other._size);
}
inline int JoyString::compare(const_pointer str) const noexcept
{
    check_invariant();
    source_offset(str, 1);
    for (size_type i = 0; i < _size; ++i)
    {
        // 내부 널 문자도 원소라서 상대 문자열이 먼저 끝나면 이쪽이 더 김
        if (!str[i])
        {
            return 1;
        }
        if (buffer()[i] != str[i])
        {
            return static_cast<unsigned char>(buffer()[i]) < static_cast<unsigned char>(str[i]) ? -1 : 1;
        }
    }
    return str[_size] ? -1 : 0;
}
inline bool JoyString::starts_with(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return other._size <= _size && compare_bytes(buffer(), other._size, other.buffer(), other._size) == 0;
}
inline bool JoyString::ends_with(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return other._size <= _size && compare_bytes(buffer() + _size - other._size, other._size, other.buffer(), other._size) == 0;
}
inline bool JoyString::starts_with(const_pointer str) const noexcept
{
    check_invariant();

    source_offset(str, 1);
    for (size_type i = 0; i < _size; ++i)
    {
        if (!str[i])
        {
            return true;
        }
        if (buffer()[i] != str[i])
        {
            return false;
        }
    }
    return !str[_size];
}
inline bool JoyString::ends_with(const_pointer str) const noexcept
{
    check_invariant();

    const size_type n = source_length(str);
    return n <= _size && compare_bytes(buffer() + _size - n, n, str, n) == 0;
}
inline bool JoyString::contains(const JoyString& other) const noexcept
{
    return find(other) != npos;
}
inline bool JoyString::contains(const_pointer str) const noexcept
{
    return find(str) != npos;
}
inline bool JoyString::contains(char value) const noexcept
{
    return find(value) != npos;
}

// --------------------------------------------------------- 문자열 편집 끝 ---------------------------------------------------------



// --------------------------------------------------------- 반복자 및 기타등등 시작 ---------------------------------------------------------

inline void JoyString::swap(JoyString& other) noexcept
{
    check_invariant();
    other.check_invariant();

    if (this == &other)
    {
        return;
    }
    // SSO에서는 포인터만 스왑하면 서로의 몸 안에 있는 버퍼를 가리키는 사태가 발생.
    // 이동 연산은 heap이면 O(1), small이면 최대 24바이트 복사.
    JoyString temp(JoyUtility::move(*this));
    *this = JoyUtility::move(other);
    other = JoyUtility::move(temp);
}
inline auto JoyString::begin() noexcept -> pointer
{
    check_invariant();
    return buffer();
}
inline auto JoyString::end() noexcept -> pointer
{
    check_invariant();
    return buffer() + _size;
}
inline auto JoyString::begin() const noexcept -> const_pointer
{
    check_invariant();
    return buffer();
}
inline auto JoyString::end() const noexcept -> const_pointer
{
    check_invariant();
    return buffer() + _size;
}
inline auto JoyString::cbegin() const noexcept -> const_pointer
{
    return begin();
}
inline auto JoyString::cend() const noexcept -> const_pointer
{
    return end();
}
inline bool operator==(const JoyString& a, const JoyString& b) noexcept
{
    return a.compare(b) == 0;
}
inline bool operator==(const JoyString& a, const char* b) noexcept
{
    return a.compare(b) == 0;
}
inline bool operator<(const JoyString& a, const JoyString& b) noexcept
{
    return a.compare(b) < 0;
}
inline bool operator>(const JoyString& a, const JoyString& b) noexcept
{
    return b < a;
}
inline bool operator<=(const JoyString& a, const JoyString& b) noexcept
{
    return !(b < a);
}
inline bool operator>=(const JoyString& a, const JoyString& b) noexcept
{
    return !(a < b);
}
inline JoyString JoyString::join(const_pointer a, size_type an, const_pointer b, size_type bn)
{
    // 최종 길이를 먼저 구하면 왼쪽을 복사한 뒤 재할당할 필요 없음
    JoyUtility::require<JoyUtility::LengthError>(bn <= max_size() - an);
    JoyString result;
    result.reserve(an + bn);
    pointer dest = result.buffer();
    JoyUtility::copy_bytes(dest, a, an);
    JoyUtility::copy_bytes(dest + an, b, bn);
    result._size = an + bn;
    dest[result._size] = '\0';
    return result;
}
inline JoyString operator+(const JoyString& a, const JoyString& b)
{
    return JoyString::join(a.data(), a.size(), b.data(), b.size());
}
inline JoyString operator+(JoyString&& a, const JoyString& b)
{
    a += b;
    return JoyUtility::move(a);
}
inline JoyString operator+(const JoyString& a, const char* b)
{
    a.check_invariant();
    return JoyString::join(a.buffer(), a.size(), b, a.source_length(b));
}
inline JoyString operator+(JoyString&& a, const char* b)
{
    a += b;
    return JoyUtility::move(a);
}
inline JoyString operator+(const char* a, const JoyString& b)
{
    b.check_invariant();
    return JoyString::join(a, b.source_length(a), b.buffer(), b.size());
}
inline JoyString operator+(const JoyString& a, char b)
{
    return JoyString::join(a.data(), a.size(), &b, 1);
}
inline JoyString operator+(JoyString&& a, char b)
{
    a += b;
    return JoyUtility::move(a);
}
inline JoyString operator+(char a, const JoyString& b)
{
    return JoyString::join(&a, 1, b.data(), b.size());
}

// --------------------------------------------------------- 반복자 및 기타등등 끝 ---------------------------------------------------------

#endif