#ifndef JOYPAIR_TPP
#define JOYPAIR_TPP

#include "JoyPair.h"

// --------------------------------------------------------- 생성자 및 대입 시작 ---------------------------------------------------------

template <JoyPairElement T, JoyPairElement U>
constexpr JoyPair<T, U>::JoyPair() noexcept(JoyUtility::NothrowConstructible<T> && JoyUtility::NothrowConstructible<U>)
    requires (JoyUtility::Constructible<T> && JoyUtility::Constructible<U>)
    : first(), second()
{
}
template <JoyPairElement T, JoyPairElement U>
template <typename A, typename B>
    requires JoyUtility::Detail::ElementConstructible<T, A&&> && JoyUtility::Detail::ElementConstructible<U, B&&>
constexpr JoyPair<T, U>::JoyPair(A&& a, B&& b) noexcept(JoyUtility::Detail::ElementNothrow<T, A&&> && JoyUtility::Detail::ElementNothrow<U, B&&>)
    : first(JoyUtility::forward<A>(a)), second(JoyUtility::forward<B>(b))
{
}

template <JoyPairElement T, JoyPairElement U>
constexpr auto JoyPair<T, U>::operator=(const JoyPair& other) noexcept(JoyUtility::NothrowCopyConstructible<T> && JoyUtility::NothrowCopyConstructible<U>)
    -> JoyPair& requires staged_copy
{
    if (this != &other)
    {
        // second가 파업해도 first까지 실직하면 안 됨
        JoyPair temp(other);
        swap(temp);
    }
    return *this;
}
template <JoyPairElement T, JoyPairElement U>
constexpr auto JoyPair<T, U>::operator=(const JoyPair& other) noexcept(JoyUtility::NothrowCopyAssignable<T> && JoyUtility::NothrowCopyAssignable<U>)
    -> JoyPair& requires (borrowed && JoyUtility::CopyAssignable<T> && JoyUtility::CopyAssignable<U>)
{
    // 참조는 이사 못 감. 집 안에 있는 값만 바뀜
    if (this != &other)
    {
        first = other.first;
        second = other.second;
    }
    return *this;
}

namespace JoyUtility
{
    template <JoyPairElement T, JoyPairElement U>
    constexpr void swap(JoyPair<T, U>& a, JoyPair<T, U>& b) noexcept(noexcept(a.swap(b)))
        requires requires { a.swap(b); }
    {
        a.swap(b);
    }
}

// --------------------------------------------------------- 원소 접근 및 교환 시작 ---------------------------------------------------------

template <JoyPairElement T, JoyPairElement U>
template <JoyUtility::size_type Index> requires (Index < 2)
constexpr decltype(auto) JoyPair<T, U>::get() & noexcept
{
    if constexpr (Index == 0)
    {
        return (first);
    }
    else
    {
        return (second);
    }
}
template <JoyPairElement T, JoyPairElement U>
template <JoyUtility::size_type Index> requires (Index < 2)
constexpr decltype(auto) JoyPair<T, U>::get() const& noexcept
{
    if constexpr (Index == 0)
    {
        return (first);
    }
    else
    {
        return (second);
    }
}
template <JoyPairElement T, JoyPairElement U>
template <JoyUtility::size_type Index> requires (Index < 2)
constexpr decltype(auto) JoyPair<T, U>::get() && noexcept
{
    if constexpr (Index == 0)
    {
        return JoyUtility::forward<T>(first);
    }
    else
    {
        return JoyUtility::forward<U>(second);
    }
}
template <JoyPairElement T, JoyPairElement U>
template <JoyUtility::size_type Index> requires (Index < 2)
constexpr decltype(auto) JoyPair<T, U>::get() const&& noexcept
{
    if constexpr (Index == 0)
    {
        return JoyUtility::forward<const T>(first);
    }
    else
    {
        return JoyUtility::forward<const U>(second);
    }
}

template <JoyPairElement T, JoyPairElement U>
constexpr void JoyPair<T, U>::swap(JoyPair& other) noexcept(safe_swap)
    requires (JoyUtility::Detail::ElementSwappable<T> && JoyUtility::Detail::ElementSwappable<U>)
{
    if (this != &other)
    {
        JoyUtility::Detail::swap_element(first, other.first);
        JoyUtility::Detail::swap_element(second, other.second);
    }
}

// --------------------------------------------------------- 비교 연산자 시작 ---------------------------------------------------------

template <JoyPairElement T, JoyPairElement U, JoyPairElement A, JoyPairElement B>
constexpr bool operator==(const JoyPair<T, U>& a, const JoyPair<A, B>& b)
    noexcept(noexcept(bool(a.first == b.first) && bool(a.second == b.second)))
    requires requires { bool(a.first == b.first) && bool(a.second == b.second); }
{
    return bool(a.first == b.first) && bool(a.second == b.second);
}
template <JoyPairElement T, JoyPairElement U, JoyPairElement A, JoyPairElement B>
constexpr bool operator<(const JoyPair<T, U>& a, const JoyPair<A, B>& b)
    noexcept(noexcept(bool(a.first < b.first) || (!bool(b.first < a.first) && bool(a.second < b.second))))
    requires requires { bool(a.first < b.first) || (!bool(b.first < a.first) && bool(a.second < b.second)); }
{
    // NaN은 양쪽 다 작지 않아도 동점이 아님. second한테 판정 넘기면 안 됨
    if constexpr (JoyUtility::Arithmetic<JoyUtility::remove_cv_t<JoyUtility::remove_reference_t<T>>>
        && JoyUtility::Arithmetic<JoyUtility::remove_cv_t<JoyUtility::remove_reference_t<A>>>)
    {
        return a.first == b.first ? bool(a.second < b.second) : a.first < b.first;
    }
    else
    {
        return bool(a.first < b.first) || (!bool(b.first < a.first) && bool(a.second < b.second));
    }
}
template <JoyPairElement T, JoyPairElement U, JoyPairElement A, JoyPairElement B>
constexpr bool operator>(const JoyPair<T, U>& a, const JoyPair<A, B>& b) noexcept(noexcept(b < a))
    requires requires { b < a; }
{
    return b < a;
}
template <JoyPairElement T, JoyPairElement U, JoyPairElement A, JoyPairElement B>
constexpr bool operator<=(const JoyPair<T, U>& a, const JoyPair<A, B>& b)
    noexcept(noexcept(bool(a.first == b.first) ? bool(a.second <= b.second) : bool(a.first < b.first)))
    requires requires { bool(a.first == b.first) ? bool(a.second <= b.second) : bool(a.first < b.first); }
{
    return bool(a.first == b.first) ? bool(a.second <= b.second) : bool(a.first < b.first);
}
template <JoyPairElement T, JoyPairElement U, JoyPairElement A, JoyPairElement B>
constexpr bool operator>=(const JoyPair<T, U>& a, const JoyPair<A, B>& b) noexcept(noexcept(b <= a))
    requires requires { b <= a; }
{
    return b <= a;
}

// --------------------------------------------------------- 편의 함수 시작 ---------------------------------------------------------

namespace JoyUtility
{
    template <typename A, typename B>
        requires requires(A&& a, B&& b) { JoyPair(JoyUtility::forward<A>(a), JoyUtility::forward<B>(b)); }
    constexpr auto make_pair(A&& a, B&& b) noexcept(noexcept(JoyPair(JoyUtility::forward<A>(a), JoyUtility::forward<B>(b))))
    {
        return JoyPair(JoyUtility::forward<A>(a), JoyUtility::forward<B>(b));
    }

    template <typename A, typename B>
        requires (is_lvalue_reference<A> && is_lvalue_reference<B>)
    constexpr auto tie(A&& a, B&& b) noexcept -> JoyPair<A, B>
    {
        return { a, b };
    }
}

#endif