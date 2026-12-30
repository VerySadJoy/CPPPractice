#ifndef JOYSTRING_INL
#define JOYSTRING_INL

#include "JoyString.h"
// using JoyString = std::string;

// --------------------------------------------------------- 내부 메모리 공사 ---------------------------------------------------------

inline bool JoyString::is_small() const noexcept
{
    return _data == _small;
}
inline void JoyString::reset() noexcept
{
    _data = _small;
    _size = 0;
    _capacity = small_capacity;
    _small[0] = '\0';
}
inline void JoyString::take(JoyString& other) noexcept
{
    check_invariant();
    // 원본 객체의 불변식이 깨졌다면 이동받은 객체까지 오염 ㄱㄴ
    // 너도 검사 좀 당하자
    other.check_invariant();

    if (other.is_small())
    {
        // 다른 객체의 인라인 버퍼를 훔쳐오면 그 객체가 죽는 순간 대참사.
        // 도둑질하면 안됨
        copy_bytes(_small, other._small, other._size + 1);
        _data = _small;
        _size = other._size;
        _capacity = small_capacity;
    }
    else
    {
        _data = other._data;
        _size = other._size;
        _capacity = other._capacity;
    }
    other.reset();
}
inline void JoyString::adopt(pointer buffer, size_type new_size, size_type new_capacity) noexcept
{
    if (!is_small())
    {
        delete[] _data;
    }
    _data = buffer;
    _size = new_size;
    _capacity = new_capacity;
}
inline void JoyString::reallocate(size_type capacity)
{
    check_invariant();

    // 죽어!
    JoyUtility::require<JoyUtility::LengthError>(capacity <= max_size());
    JoyUtility::require<JoyUtility::InvariantViolation>(capacity >= _size);

    if (capacity <= small_capacity)
    {
        if (!is_small())
        {
            copy_bytes(_small, _data, _size + 1);
            adopt(_small, _size, small_capacity);
        }
        return;
    }
    if (capacity == _capacity)
    {
        return;
    }

    // 아무 문자도 예외를 던지지 않는다. new만 성공하면 나머지는 평화롭다.
    // new char[]는 메모리 할당 실패 시 예외를 던질 수 있어서 noexcept 못 붙이는 중
    pointer fresh = new char[capacity + 1];
    copy_bytes(fresh, _data, _size + 1);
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
inline void JoyString::copy_bytes(pointer dest, const_pointer src, size_type count) noexcept
{
    for (size_type i = 0; i < count; ++i)
    {
        dest[i] = src[i];
    }
}
inline void JoyString::move_bytes(pointer dest, const_pointer src, size_type count) noexcept
{
    // overlap이면 같은 배열 안에서만 주소 순서가 중요하다.
    // 별개 배열에서는 어느 방향으로 복사해도 결과가 동일하다.
    if (!count || dest == src)
    {
        return;
    }

    // 겹치지 않는 배열에서는 어느 방향으로 복사하든 알빠노
    if (dest < src)
    {
        copy_bytes(dest, src, count);
    }
    else
    {
        while (count)
        {
            --count;
            dest[count] = src[count];
        }
    }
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
inline bool JoyString::aliases(const_pointer source) const noexcept
{
    if (!source)
    {
        return false;
    }

    static_assert(sizeof(size_type) >= sizeof(const_pointer));

    const size_type base = reinterpret_cast<size_type>(_data);
    const size_type address = reinterpret_cast<size_type>(source);

    // Overflow 방지용 뺄셈
    // 포인터를 정수로 변환했을 때 주소 순서가 보존된다는 것은 모든 C++ 구현에서 보장되는 성질 X
    // 일반적인 x64 환경을 전제로 선택한 최적화
    // 할당된 여유 공간까지 alias 검사 대상으로 삼지 않고 _size를 쓰는 이유
    // reserve()는 메모리를 확보하는 함수
    // 문자열의 논리적 크기를 증가시키는 함수가 아님
    // 여유 공간의 문자는 초기화가 된지 안된지 모름
    return address >= base && address - base <= _size;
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
    copy_bytes(_data, str, count);
    _size = count;
    _data[_size] = '\0';
}
inline JoyString::JoyString(size_type count, char value) : JoyString()
{
    resize(count, value);
}
// 이미 data()에 불변식 검사를 구현해서 _data에 직접 접근할 이유 X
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
        delete[] _data;
    }
}
inline JoyString& JoyString::operator=(const JoyString& other)
{
    if (this != &other)
    {
        check_invariant();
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
            delete[] _data;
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

    _data[0] = value;
    _data[1] = '\0';
    _size = 1;

    return *this;
}

// --------------------------------------------------------- 생성자와 칭구들 끝 ---------------------------------------------------------



// --------------------------------------------------------- 원소 접근 및 용량 시작 ---------------------------------------------------------

// 가변 포인터를 외부에 노출했기 때문에 클래스 내부에서 불변식을 완전히 강제할 수 없는 문제 해결용 검사
// 이미 해제된 포인터나 실제 할당 크기까지 검증은 뭐 알빠노!
inline void JoyString::check_invariant() const noexcept
{
    JoyUtility::require<JoyUtility::InvariantViolation>(_data != nullptr);
    JoyUtility::require<JoyUtility::InvariantViolation>(_size <= _capacity);
    JoyUtility::require<JoyUtility::InvariantViolation>(_capacity >= small_capacity);
    JoyUtility::require<JoyUtility::InvariantViolation>(_capacity <= max_size());

    // small 상태와 capacity가 서로 일치해야 함
    JoyUtility::require<JoyUtility::InvariantViolation>(is_small() == (_capacity == small_capacity));

    // 크기와 용량 검사 이후에 메모리를 참조
    JoyUtility::require<JoyUtility::InvariantViolation>(_data[_size] == '\0');
}
// std::string과 달리 JoyString은 index == size()인 경우에도 접근을 금지
// \0을 일반 원소로 취급하지 않겠다는 의도
inline auto JoyString::operator[](size_type index) noexcept -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return _data[index];
}
inline auto JoyString::operator[](size_type index) const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return _data[index];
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
    return _data[0];
}
inline auto JoyString::front() const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[0];
}
inline auto JoyString::back() noexcept -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[_size - 1];
}

inline auto JoyString::back() const noexcept -> const_reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[_size - 1];
}
inline auto JoyString::data() noexcept -> pointer
{
    check_invariant();
    return _data;
}
inline auto JoyString::data() const noexcept -> const_pointer
{
    check_invariant();
    return _data;
}
inline auto JoyString::c_str() const noexcept -> const_pointer
{
    check_invariant();
    return _data;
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
    return _capacity;
}
inline bool JoyString::empty() const noexcept
{
    return _size == 0;
}
inline void JoyString::reserve(size_type capacity)
{
    check_invariant();

    JoyUtility::require<JoyUtility::LengthError>(capacity <= max_size());

    if (capacity > _capacity)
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
    _data[0] = '\0';
}
inline void JoyString::resize(size_type new_size, char value)
{
    check_invariant();

    JoyUtility::require<JoyUtility::LengthError>(new_size <= max_size());
    if (new_size > _size)
    {
        if (new_size > _capacity)
        {
            reallocate(JoyUtility::growth_for(_capacity, new_size, max_size()));
        }
        fill_bytes(_data + _size, new_size - _size, value);
    }
    _size = new_size;
    _data[_size] = '\0';
}
inline void JoyString::push_back(char value)
{
    append(1, value);
}
inline void JoyString::pop_back() noexcept
{
    check_invariant();

    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    _data[--_size] = '\0';
}

// --------------------------------------------------------- 원소 접근 및 용량 끝 ---------------------------------------------------------



// --------------------------------------------------------- 문자열 편집 시작 ---------------------------------------------------------

inline JoyString& JoyString::replace(size_type index, size_type count, const_pointer str, size_type str_count)
{
    check_invariant();

    JoyUtility::require<JoyUtility::OutOfRange>(index <= _size);
    JoyUtility::require<JoyUtility::NullPointer>(str != nullptr || str_count == 0);

    const size_type removed = JoyUtility::min(count, _size - index);
    const size_type retained = _size - removed;
    JoyUtility::require<JoyUtility::LengthError>(str_count <= max_size() - retained);
    const size_type new_size = retained + str_count;
    const size_type tail = index + removed;
    const size_type tail_count = _size - tail + 1; // NUL도 같이 이사.

    if (new_size > _capacity)
    {
        const size_type new_capacity = JoyUtility::growth_for(_capacity, new_size, max_size());
        pointer fresh = new char[new_capacity + 1];

        // 이전 버퍼는 아직 살아 있으므로 str이 나 자신을 가리켜도 OK.
        copy_bytes(fresh, _data, index);
        copy_bytes(fresh + index, str, str_count);
        copy_bytes(fresh + index + str_count, _data + tail, tail_count);
        adopt(fresh, new_size, new_capacity);
        return *this;
    }

    if (str_count <= removed)
    {
        // 줄이거나 동일 크기라면 삽입 대상부터 복사해도 tail은 손상되지 않는다.
        move_bytes(_data + index, str, str_count);
        move_bytes(_data + index + str_count, _data + tail, tail_count);
    }
    else if (tail == _size)
    {
        // 뒤에 붙이는 경우에는 source가 NUL을 포함하더라도 먼저 복사하고
        // 마지막에 새로운 NUL을 써주면 된다.
        move_bytes(_data + index, str, str_count);
    }
    else
    {
        // 가운데를 넓히려면 꼬리를 먼저 밀어야 한다.
        // str이 내 버퍼를 참조하는 분탕 케이스는 움직이기 전에 스냅샷을 뜬다.
        if (aliases(str))
        {
            JoyString snapshot(str, str_count); // 할당 실패 시 원본 불변
            move_bytes(_data + index + str_count, _data + tail, tail_count);
            copy_bytes(_data + index, snapshot._data, str_count);
        }
        else
        {
            move_bytes(_data + index + str_count, _data + tail, tail_count);
            copy_bytes(_data + index, str, str_count);
        }
    }

    _size = new_size;
    _data[_size] = '\0';
    return *this;
}
inline JoyString& JoyString::replace(size_type i, size_type n, const_pointer str)
{
    check_invariant();
    return replace(i, n, str, c_length(str));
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
    check_invariant();
    return assign(str, c_length(str));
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
    check_invariant();
    return append(str, c_length(str));
}
inline JoyString& JoyString::append(const JoyString& other)
{
    return append(other.data(), other.size());
}
inline JoyString& JoyString::append(size_type count, char value)
{
    check_invariant();

    // resize()에서 길이를 검사하더라도 여기서의 검사 필요
    // _size + count에서 먼저 오버플로우가 발생하면 resize()에는 이미 잘못된 값이 전달되기 때문
    JoyUtility::require<JoyUtility::LengthError>(count <= max_size() - _size);
    resize(_size + count, value);
    return *this;
}
inline JoyString& JoyString::insert(size_type index, const_pointer str, size_type n)
{
    return replace(index, 0, str, n);
}
inline JoyString& JoyString::insert(size_type index, const_pointer str)
{
    check_invariant();
    return insert(index, str, c_length(str));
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

    return JoyString(_data + index, JoyUtility::min(count, _size - index));
}
inline auto JoyString::find(const_pointer str, size_type index, size_type count) const noexcept -> size_type
{
    check_invariant();
    JoyUtility::require<JoyUtility::NullPointer>(str != nullptr || count == 0);

    if (index > _size || count > _size - index)
    {
        return npos;
    }
    for (size_type i = index; i <= _size - count; ++i)
    {
        if (compare_bytes(_data + i, count, str, count) == 0)
        {
            return i;
        }
    }
    return npos;
}
inline auto JoyString::find(const_pointer str, size_type i) const noexcept -> size_type
{
    check_invariant();
    return find(str, i, c_length(str));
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

    if (other._size > _size)
    {
        return npos;
    }
    for (size_type i = JoyUtility::min(index, _size - other._size); ; --i)
    {
        if (compare_bytes(_data + i, other._size, other._data, other._size) == 0)
        {
            return i;
        }
        if (i == 0)
        {
            return npos;
        }
    }
}
inline auto JoyString::rfind(const_pointer str, size_type index) const noexcept -> size_type
{
    check_invariant();

    const size_type count = c_length(str);

    if (count > _size)
    {
        return npos;
    }
    for (size_type i = JoyUtility::min(index, _size - count); ; --i)
    {
        if (compare_bytes(_data + i, count, str, count) == 0)
        {
            return i;
        }
        if (i == 0)
        {
            return npos;
        }
    }
}
inline auto JoyString::rfind(char value, size_type index) const noexcept -> size_type
{
    check_invariant();

    if (_size == 0)
    {
        return npos;
    }

    for (size_type i = JoyUtility::min(index, _size - 1); ; --i)
    {
        if (_data[i] == value)
        {
            return i;
        }
        if (i == 0)
        {
            return npos;
        }
    }
}
inline int JoyString::compare(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return compare_bytes(_data, _size, other._data, other._size);
}
inline int JoyString::compare(const_pointer str) const noexcept
{
    check_invariant();
    return compare_bytes(_data, _size, str, c_length(str));
}
inline bool JoyString::starts_with(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return other._size <= _size && compare_bytes(_data, other._size, other._data, other._size) == 0;
}
inline bool JoyString::ends_with(const JoyString& other) const noexcept
{
    check_invariant();
    other.check_invariant();

    return other._size <= _size && compare_bytes(_data + _size - other._size, other._size, other._data, other._size) == 0;
}
inline bool JoyString::starts_with(const_pointer str) const noexcept
{
    check_invariant();

    const size_type n = c_length(str);
    return n <= _size && compare_bytes(_data, n, str, n) == 0;
}
inline bool JoyString::ends_with(const_pointer str) const noexcept
{
    check_invariant();

    const size_type n = c_length(str);
    return n <= _size && compare_bytes(_data + _size - n, n, str, n) == 0;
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
    return _data;
}
inline auto JoyString::end() noexcept -> pointer
{
    check_invariant();
    return _data + _size;
}
inline auto JoyString::begin() const noexcept -> const_pointer
{
    check_invariant();
    return _data;
}
inline auto JoyString::end() const noexcept -> const_pointer
{
    check_invariant();
    return _data + _size;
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
inline JoyString operator+(JoyString a, const JoyString& b)
{
    a += b; return a;
}
inline JoyString operator+(JoyString a, const char* b)
{
    a += b; return a;
}
inline JoyString operator+(const char* a, const JoyString& b)
{
    JoyString result(a); result += b; return result;
}
inline JoyString operator+(JoyString a, char b)
{
    a += b; return a;
}
inline JoyString operator+(char a, const JoyString& b)
{
    JoyString result(1, a); result += b; return result;
}

// --------------------------------------------------------- 반복자 및 기타등등 끝 ---------------------------------------------------------

#endif