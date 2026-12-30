#ifndef JOYTUPLE_TPP
#define JOYTUPLE_TPP

#include "JoyTuple.h"

// --------------------------------------------------------- 원소 접근 시작 ---------------------------------------------------------

template <JoyUtility::ProductElement... Types>
template <JoyUtility::size_type I> requires (I < sizeof...(Types))
constexpr decltype(auto) JoyTuple<Types...>::get() & noexcept
{
    return (JoyUtility::Detail::leaf<I>(static_cast<Storage&>(*this)).value);
}
template <JoyUtility::ProductElement... Types>
template <JoyUtility::size_type I> requires (I < sizeof...(Types))
constexpr decltype(auto) JoyTuple<Types...>::get() const& noexcept
{
    return (JoyUtility::Detail::leaf<I>(static_cast<const Storage&>(*this)).value);
}
template <JoyUtility::ProductElement... Types>
template <JoyUtility::size_type I> requires (I < sizeof...(Types))
constexpr decltype(auto) JoyTuple<Types...>::get() && noexcept
{
    // 튜플을 옮겨도 빌려온 물건의 소유권까지 딸려오진 않음
    return JoyUtility::forward<element_type<I>>(get<I>());
}
template <JoyUtility::ProductElement... Types>
template <JoyUtility::size_type I> requires (I < sizeof...(Types))
constexpr decltype(auto) JoyTuple<Types...>::get() const&& noexcept
{
    return JoyUtility::forward<const element_type<I>>(get<I>());
}

// --------------------------------------------------------- 대입 및 교환 시작 ---------------------------------------------------------

template <JoyUtility::ProductElement... Types>
constexpr auto JoyTuple<Types...>::operator=(const JoyTuple& other) noexcept((JoyUtility::NothrowCopyConstructible<Types> && ...))
    -> JoyTuple& requires staged_copy
{
    if (this != &other)
    {
        // 마지막 놈이 복사를 거부해도 앞줄까지 연대책임 지울 순 없음
        JoyTuple temp(other);
        swap(temp);
    }
    return *this;
}
template <JoyUtility::ProductElement... Types>
constexpr auto JoyTuple<Types...>::operator=(const JoyTuple& other) noexcept((JoyUtility::NothrowCopyAssignable<Types> && ...))
    -> JoyTuple& requires (borrowed && (JoyUtility::CopyAssignable<Types> && ...))
{
    if (this != &other)
    {
        this->assign(other);
    }
    return *this;
}
template <JoyUtility::ProductElement... Types>
constexpr auto JoyTuple<Types...>::operator=(JoyTuple&& other) noexcept(noexcept(this->assign(JoyUtility::move(other))))
    -> JoyTuple& requires (borrowed && Storage::template assignable<JoyTuple>)
{
    if (this != &other)
    {
        this->assign(JoyUtility::move(other));
    }
    return *this;
}
template <JoyUtility::ProductElement... Types>
constexpr void JoyTuple<Types...>::swap(JoyTuple& other) noexcept(safe_swap)
    requires (JoyUtility::Detail::ElementSwappable<Types> && ...)
{
    if (this != &other)
    {
        this->exchange(other);
    }
}

// --------------------------------------------------------- 편의 함수 시작 ---------------------------------------------------------

namespace JoyUtility
{
    template <ProductElement... Types>
    constexpr void swap(JoyTuple<Types...>& a, JoyTuple<Types...>& b) noexcept(noexcept(a.swap(b)))
        requires requires { a.swap(b); }
    {
        a.swap(b);
    }

    template <typename... Args>
        requires requires(Args&&... args) { JoyTuple(JoyUtility::forward<Args>(args)...); }
    constexpr auto make_tuple(Args&&... args) noexcept(noexcept(JoyTuple(JoyUtility::forward<Args>(args)...)))
    {
        return JoyTuple(JoyUtility::forward<Args>(args)...);
    }

    template <typename... Args> requires (is_lvalue_reference<Args> && ...)
    constexpr auto tie_tuple(Args&&... args) noexcept -> JoyTuple<Args...>
    {
        return JoyTuple<Args...>(args...);
    }

    // 두 명이면 기존 JoyPair가 담당함. 밥그릇은 지켜줘야 함
    template <typename... Args> requires (sizeof...(Args) != 2 && (is_lvalue_reference<Args> && ...))
    constexpr auto tie(Args&&... args) noexcept -> JoyTuple<Args...>
    {
        return JoyUtility::tie_tuple(args...);
    }

    namespace Detail
    {
        template <typename F, typename P, size_type... I>
        constexpr auto apply_impl(F&& fn, P&& source, Indices<I...>)
            noexcept(noexcept(JoyUtility::forward<F>(fn)(JoyUtility::get<I>(JoyUtility::forward<P>(source))...)))
            -> decltype(JoyUtility::forward<F>(fn)(JoyUtility::get<I>(JoyUtility::forward<P>(source))...))
        {
            return JoyUtility::forward<F>(fn)(JoyUtility::get<I>(JoyUtility::forward<P>(source))...);
        }
    }

    template <typename F, Detail::ProductSource P>
    constexpr auto apply(F&& fn, P&& source)
        noexcept(noexcept(Detail::apply_impl(JoyUtility::forward<F>(fn), JoyUtility::forward<P>(source), Detail::indices<remove_cvref_t<P>::size()>())))
        -> decltype(Detail::apply_impl(JoyUtility::forward<F>(fn), JoyUtility::forward<P>(source), Detail::indices<remove_cvref_t<P>::size()>()))
    {
        return Detail::apply_impl(JoyUtility::forward<F>(fn), JoyUtility::forward<P>(source), Detail::indices<remove_cvref_t<P>::size()>());
    }
}

#endif
