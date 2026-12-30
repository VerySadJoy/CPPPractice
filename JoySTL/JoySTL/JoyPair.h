#ifndef JOYPAIR_H
#define JOYPAIR_H

#include "JoyUtility.h"

template <typename T>
concept JoyPairElement = JoyUtility::ProductElement<T>;

template <JoyPairElement T, JoyPairElement U>
struct JoyPair
{
    using first_type = T;
    using second_type = U;
    static constexpr JoyUtility::size_type size() noexcept { return 2; }

    template <typename V> requires JoyUtility::Detail::UniqueElement<V, T, U>
    static constexpr JoyUtility::size_type index_of() noexcept
    {
        return JoyUtility::Detail::type_index<V, T, U>();
    }

    T first;
    U second;

private:
    static constexpr bool borrowed = JoyUtility::is_lvalue_reference<T> || JoyUtility::is_lvalue_reference<U>;
    static constexpr bool safe_swap = JoyUtility::Detail::ElementNothrowSwap<T> && JoyUtility::Detail::ElementNothrowSwap<U>;
    static constexpr bool staged_copy = !borrowed && safe_swap && JoyUtility::CopyConstructible<T> && JoyUtility::CopyConstructible<U>
        && JoyUtility::CopyAssignable<T> && JoyUtility::CopyAssignable<U>
        && !(JoyUtility::NothrowCopyAssignable<T> && JoyUtility::NothrowCopyAssignable<U>);

public:
    constexpr JoyPair() noexcept(JoyUtility::NothrowConstructible<T> && JoyUtility::NothrowConstructible<U>)
        requires (JoyUtility::Constructible<T> && JoyUtility::Constructible<U>);

    template <typename A, typename B>
        requires JoyUtility::Detail::ElementConstructible<T, A&&> && JoyUtility::Detail::ElementConstructible<U, B&&>
    explicit(!(JoyUtility::ImplicitlyConvertible<A&&, T> && JoyUtility::ImplicitlyConvertible<B&&, U>))
    constexpr JoyPair(A&& a, B&& b) noexcept(JoyUtility::Detail::ElementNothrow<T, A&&> && JoyUtility::Detail::ElementNothrow<U, B&&>);

    constexpr JoyPair(const JoyPair&) = default;
    constexpr JoyPair(JoyPair&&) = default;

    // 임시 쌍을 const&로 세탁하면 수명 검사를 우회할 수 있어 그대로 전달함
    template <JoyUtility::Detail::ProductSource P>
        requires (JoyUtility::remove_cvref_t<P>::size() == 2 && !JoyUtility::same<JoyUtility::remove_cvref_t<P>, JoyPair>
            && !JoyUtility::is_lvalue_reference<T> && !JoyUtility::is_lvalue_reference<U>
            && JoyUtility::Constructible<T, JoyUtility::Detail::product_arg_t<0, P>>
            && JoyUtility::Constructible<U, JoyUtility::Detail::product_arg_t<1, P>>)
    explicit(!(JoyUtility::ImplicitlyConvertible<JoyUtility::Detail::product_arg_t<0, P>, T>
        && JoyUtility::ImplicitlyConvertible<JoyUtility::Detail::product_arg_t<1, P>, U>))
    constexpr JoyPair(P&& other) noexcept(JoyUtility::NothrowConstructible<T, JoyUtility::Detail::product_arg_t<0, P>>
        && JoyUtility::NothrowConstructible<U, JoyUtility::Detail::product_arg_t<1, P>>)
        : JoyPair(JoyUtility::get<0>(JoyUtility::forward<P>(other)), JoyUtility::get<1>(JoyUtility::forward<P>(other)))
    {
    }

    constexpr JoyPair& operator=(const JoyPair&) requires (!borrowed && !staged_copy) = default;
    constexpr JoyPair& operator=(JoyPair&&) requires (!borrowed) = default;

    constexpr JoyPair& operator=(const JoyPair& other) noexcept(JoyUtility::NothrowCopyConstructible<T> && JoyUtility::NothrowCopyConstructible<U>)
        requires staged_copy;

    constexpr JoyPair& operator=(const JoyPair& other) noexcept(JoyUtility::NothrowCopyAssignable<T> && JoyUtility::NothrowCopyAssignable<U>)
        requires (borrowed && JoyUtility::CopyAssignable<T> && JoyUtility::CopyAssignable<U>);

    // 쌍을 옮긴다고 빌린 물건까지 들고 튀면 절도임
    constexpr JoyPair& operator=(JoyPair&& other) noexcept(noexcept(first = JoyUtility::forward<T>(other.first))
        && noexcept(second = JoyUtility::forward<U>(other.second)))
        requires (borrowed && requires(T& a, U& b)
        {
            a = JoyUtility::forward<T>(a);
            b = JoyUtility::forward<U>(b);
        })
    {
        if (this != &other)
        {
            first = JoyUtility::forward<T>(other.first);
            second = JoyUtility::forward<U>(other.second);
        }
        return *this;
    }

    template <JoyUtility::Detail::ProductSource P>
        requires (JoyUtility::remove_cvref_t<P>::size() == 2 && !JoyUtility::same<JoyUtility::remove_cvref_t<P>, JoyPair>
            && requires(T& a, U& b, P&& source)
            {
                a = JoyUtility::get<0>(JoyUtility::forward<P>(source));
                b = JoyUtility::get<1>(JoyUtility::forward<P>(source));
            })
    constexpr JoyPair& operator=(P&& other) noexcept(noexcept(first = JoyUtility::get<0>(JoyUtility::forward<P>(other)))
        && noexcept(second = JoyUtility::get<1>(JoyUtility::forward<P>(other))))
    {
        first = JoyUtility::get<0>(JoyUtility::forward<P>(other));
        second = JoyUtility::get<1>(JoyUtility::forward<P>(other));
        return *this;
    }

    template <JoyUtility::size_type Index> requires (Index < 2)
    constexpr decltype(auto) get() & noexcept;
    template <JoyUtility::size_type Index> requires (Index < 2)
    constexpr decltype(auto) get() const& noexcept;
    template <JoyUtility::size_type Index> requires (Index < 2)
    constexpr decltype(auto) get() && noexcept;
    template <JoyUtility::size_type Index> requires (Index < 2)
    constexpr decltype(auto) get() const&& noexcept;

    constexpr void swap(JoyPair& other) noexcept(safe_swap)
        requires (JoyUtility::Detail::ElementSwappable<T> && JoyUtility::Detail::ElementSwappable<U>);
};

namespace JoyUtility::Detail
{
    template <JoyPairElement T, JoyPairElement U>
    inline constexpr bool is_pair<JoyPair<T, U>> = true;
}

// 자동 추론은 값을 소유함. 남의 집 열쇠가 필요하면 tie()를 쓰면 됨
template <typename T, typename U>
JoyPair(T, U) -> JoyPair<T, U>;

#include "JoyPair.tpp"
#endif