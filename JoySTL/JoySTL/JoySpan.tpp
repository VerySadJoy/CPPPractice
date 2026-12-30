#ifndef JOYSPAN_TPP
#define JOYSPAN_TPP

#include "JoySpan.h"

// --------------------------------------------------------- 생성자 및 내부 검사 시작 ---------------------------------------------------------

template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr JoySpan<T, Extent>::JoySpan() noexcept requires (Extent == 0 || Extent == dynamic_extent)
    : Size(0)
{
}
// 검사한 구간을 자를 때는 원본의 정렬과 주소 범위가 유지됨
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr JoySpan<T, Extent>::JoySpan(Slice, pointer data, size_type count) noexcept : Size(count), _data(data)
{
}
template <JoySpanElement T, JoyUtility::size_type Extent>
void JoySpan<T, Extent>::check_address() const noexcept
{
    JoyUtility::require<JoyUtility::NullPointer>(_data != nullptr || empty());
    JoyUtility::require<JoyUtility::LengthError>(size() <= max_size());

    // 실제 할당 크기는 알 수 없지만 끝 주소가 돌아가는 경우는 잡을 수 있음
    const size_type address = reinterpret_cast<size_type>(_data);
    JoyUtility::require<JoyUtility::InvalidArgument>(address % alignof(T) == 0);
    JoyUtility::require<JoyUtility::LengthError>(size_bytes() <= dynamic_extent - address);
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::offset(size_type index) const noexcept -> pointer
{
    return index ? _data + index : _data;
}

// --------------------------------------------------------- 원소 접근 및 상태 조회 시작 ---------------------------------------------------------

template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::operator[](JoyUtility::Integer auto index) const noexcept -> reference
{
    const size_type i = static_cast<size_type>(index);
    JoyUtility::require<JoyUtility::OutOfRange>(i < size());
    return _data[i];
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::at(JoyUtility::Integer auto index) const noexcept -> reference
{
    return (*this)[index];
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::front() const noexcept -> reference
{
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[0];
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::back() const noexcept -> reference
{
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[size() - 1];
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::data() const noexcept -> pointer
{
    return _data;
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::size() const noexcept -> size_type
{
    return this->_size;
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::size_bytes() const noexcept -> size_type
{
    return size() * sizeof(T);
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr bool JoySpan<T, Extent>::empty() const noexcept
{
    return size() == 0;
}

// --------------------------------------------------------- 관찰 범위 수정 시작 ---------------------------------------------------------

template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::first(JoyUtility::Integer auto count) const noexcept -> JoySpan<T>
{
    return subspan(0, count);
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::last(JoyUtility::Integer auto count) const noexcept -> JoySpan<T>
{
    const size_type n = static_cast<size_type>(count);
    JoyUtility::require<JoyUtility::OutOfRange>(n <= size());
    return { typename JoySpan<T>::Slice{}, offset(size() - n), n };
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::subspan(JoyUtility::Integer auto index) const noexcept -> JoySpan<T>
{
    const size_type i = static_cast<size_type>(index);
    JoyUtility::require<JoyUtility::OutOfRange>(i <= size());
    return { typename JoySpan<T>::Slice{}, offset(i), size() - i };
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::subspan(JoyUtility::Integer auto index, JoyUtility::Integer auto count) const noexcept -> JoySpan<T>
{
    const size_type i = static_cast<size_type>(index);
    const size_type n = static_cast<size_type>(count);
    // i + n이 넘칠 수 있으니 남은 개수로 검사함
    JoyUtility::require<JoyUtility::OutOfRange>(i <= size() && n <= size() - i);
    return { typename JoySpan<T>::Slice{}, offset(i), n };
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr void JoySpan<T, Extent>::remove_prefix(JoyUtility::Integer auto count) noexcept requires (Extent == dynamic_extent)
{
    *this = subspan(count);
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr void JoySpan<T, Extent>::remove_suffix(JoyUtility::Integer auto count) noexcept requires (Extent == dynamic_extent)
{
    const size_type n = static_cast<size_type>(count);
    JoyUtility::require<JoyUtility::OutOfRange>(n <= size());
    this->_size -= n;
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr void JoySpan<T, Extent>::swap(JoySpan& other) noexcept
{
    JoySpan temp = *this;
    *this = other;
    other = temp;
}

// --------------------------------------------------------- 반복자 시작 ---------------------------------------------------------

template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::begin() const noexcept -> iterator
{
    return _data;
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::end() const noexcept -> iterator
{
    return offset(size());
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::cbegin() const noexcept -> const_iterator
{
    return begin();
}
template <JoySpanElement T, JoyUtility::size_type Extent>
constexpr auto JoySpan<T, Extent>::cend() const noexcept -> const_iterator
{
    return end();
}

#endif