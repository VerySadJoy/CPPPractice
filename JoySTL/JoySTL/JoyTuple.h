#ifndef JOYTUPLE_H
#define JOYTUPLE_H

#include "JoyPair.h"

namespace JoyUtility::Detail
{
    template <size_type... I> struct Indices {};

    // 번호표를 한 장씩 뽑으면 컴파일러가 재귀 지옥에서 번호표 뽑게 됨
    template <size_type... I, size_type... J>
    constexpr auto join_indices(Indices<I...>, Indices<J...>) noexcept -> Indices<I..., (sizeof...(I) + J)...>
    {
        return {};
    }
    template <size_type N>
    constexpr auto indices() noexcept
    {
        if constexpr (N == 0)
        {
            return Indices<>{};
        }
        else if constexpr (N == 1)
        {
            return Indices<0>{};
        }
        else
        {
            return join_indices(indices<N / 2>(), indices<N - N / 2>());
        }
    }

    // 같은 타입이 여러 번 들어와도 번지수는 달라야 함
    template <size_type I, typename T>
    struct TupleLeaf
    {
        T value;

        constexpr TupleLeaf() noexcept(NothrowConstructible<T>) requires Constructible<T> : value() {}

        template <typename Arg>
            requires ElementConstructible<T, Arg&&>
        constexpr explicit TupleLeaf(Arg&& arg) noexcept(ElementNothrow<T, Arg&&>) : value(JoyUtility::forward<Arg>(arg)) {}
    };

    template <size_type I, typename T>
    constexpr TupleLeaf<I, T>& leaf(TupleLeaf<I, T>& item) noexcept
    {
        return item;
    }
    template <size_type I, typename T>
    constexpr const TupleLeaf<I, T>& leaf(const TupleLeaf<I, T>& item) noexcept
    {
        return item;
    }

    struct Direct {};
    struct Expand {};

    template <typename Sequence, typename... Types> struct TupleStorage;

    template <size_type... I, typename... Types>
    struct TupleStorage<Indices<I...>, Types...> : TupleLeaf<I, Types>...
    {
        constexpr TupleStorage() = default;

        template <typename... Args>
        constexpr TupleStorage(Direct, Args&&... args) noexcept((ElementNothrow<Types, Args&&> && ...))
            : TupleLeaf<I, Types>(JoyUtility::forward<Args>(args))...
        {
        }

        template <typename P>
        static constexpr bool accepts = (ElementConstructible<Types, product_arg_t<I, P>> && ...);
        template <typename P>
        static constexpr bool implicit = (ImplicitlyConvertible<product_arg_t<I, P>, Types> && ...);
        template <typename P>
        static constexpr bool safe = (ElementNothrow<Types, product_arg_t<I, P>> && ...);

        template <typename P>
        constexpr TupleStorage(Expand, P&& source) noexcept(safe<P>)
            : TupleLeaf<I, Types>(JoyUtility::get<I>(JoyUtility::forward<P>(source)))...
        {
        }

        template <typename P>
        static constexpr bool assignable = requires(TupleStorage& dest, P&& source)
        {
            (static_cast<void>(leaf<I>(dest).value = JoyUtility::get<I>(JoyUtility::forward<P>(source))), ...);
        };

        template <typename P>
        constexpr void assign(P&& source) noexcept((noexcept(leaf<I>(*this).value = JoyUtility::get<I>(JoyUtility::forward<P>(source))) && ...))
        {
            // 쉼표에도 사용자 정의 연산자가 끼어들 수 있어서 대입 결과를 버림
            (static_cast<void>(leaf<I>(*this).value = JoyUtility::get<I>(JoyUtility::forward<P>(source))), ...);
        }

        constexpr void exchange(TupleStorage& other) noexcept((ElementNothrowSwap<Types> && ...))
        {
            (swap_element(leaf<I>(*this).value, leaf<I>(other).value), ...);
        }
    };

    template <typename... Types>
    using tuple_storage_t = TupleStorage<decltype(indices<sizeof...(Types)>()), Types...>;
}

template <JoyUtility::ProductElement... Types>
class JoyTuple : private JoyUtility::Detail::tuple_storage_t<Types...>
{
public:
    using size_type = JoyUtility::size_type;
    static constexpr size_type size() noexcept { return sizeof...(Types); }
    static constexpr bool empty() noexcept { return size() == 0; }

    template <typename T> requires JoyUtility::Detail::UniqueElement<T, Types...>
    static constexpr size_type index_of() noexcept
    {
        return JoyUtility::Detail::type_index<T, Types...>();
    }

private:
    using Storage = JoyUtility::Detail::tuple_storage_t<Types...>;
    static constexpr bool borrowed = (JoyUtility::is_lvalue_reference<Types> || ...);
    static constexpr bool safe_swap = (JoyUtility::Detail::ElementNothrowSwap<Types> && ...);
    static constexpr bool staged_copy = !borrowed && safe_swap && (JoyUtility::CopyConstructible<Types> && ...)
        && (JoyUtility::CopyAssignable<Types> && ...) && !(JoyUtility::NothrowCopyAssignable<Types> && ...);

public:
    constexpr JoyTuple() requires (JoyUtility::Constructible<Types> && ...) = default;
    constexpr JoyTuple(const JoyTuple&) = default;
    constexpr JoyTuple(JoyTuple&&) = default;

    template <typename... Args>
        requires (sizeof...(Args) == sizeof...(Types) && sizeof...(Args) != 0
            && !(sizeof...(Args) == 1 && (JoyUtility::same<JoyUtility::remove_cvref_t<Args>, JoyTuple> && ...))
            && (JoyUtility::Detail::ElementConstructible<Types, Args&&> && ...))
    explicit(!(JoyUtility::ImplicitlyConvertible<Args&&, Types> && ...))
    constexpr JoyTuple(Args&&... args) noexcept((JoyUtility::Detail::ElementNothrow<Types, Args&&> && ...))
        : Storage(JoyUtility::Detail::Direct{}, JoyUtility::forward<Args>(args)...)
    {
    }

    template <JoyUtility::Detail::ProductSource P>
        requires (!JoyUtility::same<JoyUtility::remove_cvref_t<P>, JoyTuple> && JoyUtility::remove_cvref_t<P>::size() == sizeof...(Types)
            && !(sizeof...(Types) == 1 && (JoyUtility::Detail::ElementConstructible<Types, P&&> && ...))
            && Storage::template accepts<P>)
    explicit(!Storage::template implicit<P>)
    constexpr JoyTuple(P&& source) noexcept(Storage::template safe<P>)
        : Storage(JoyUtility::Detail::Expand{}, JoyUtility::forward<P>(source))
    {
    }

    template <size_type I> requires (I < sizeof...(Types))
    constexpr decltype(auto) get() & noexcept;
    template <size_type I> requires (I < sizeof...(Types))
    constexpr decltype(auto) get() const& noexcept;
    template <size_type I> requires (I < sizeof...(Types))
    constexpr decltype(auto) get() && noexcept;
    template <size_type I> requires (I < sizeof...(Types))
    constexpr decltype(auto) get() const&& noexcept;

    template <size_type I> requires (I < sizeof...(Types))
    using element_type = decltype(JoyUtility::Detail::leaf<I>(JoyUtility::Detail::product_source<Storage&>()).value);

    template <typename T> requires JoyUtility::Detail::UniqueElement<T, Types...>
    constexpr decltype(auto) get() & noexcept
    {
        return get<index_of<T>()>();
    }
    template <typename T> requires JoyUtility::Detail::UniqueElement<T, Types...>
    constexpr decltype(auto) get() const& noexcept
    {
        return get<index_of<T>()>();
    }
    template <typename T> requires JoyUtility::Detail::UniqueElement<T, Types...>
    constexpr decltype(auto) get() && noexcept
    {
        return JoyUtility::move(*this).template get<index_of<T>()>();
    }
    template <typename T> requires JoyUtility::Detail::UniqueElement<T, Types...>
    constexpr decltype(auto) get() const&& noexcept
    {
        return JoyUtility::move(*this).template get<index_of<T>()>();
    }

    constexpr JoyTuple& operator=(const JoyTuple&) requires (!borrowed && !staged_copy) = default;
    constexpr JoyTuple& operator=(JoyTuple&&) requires (!borrowed) = default;

    constexpr JoyTuple& operator=(const JoyTuple& other) noexcept((JoyUtility::NothrowCopyConstructible<Types> && ...))
        requires staged_copy;

    constexpr JoyTuple& operator=(const JoyTuple& other) noexcept((JoyUtility::NothrowCopyAssignable<Types> && ...))
        requires (borrowed && (JoyUtility::CopyAssignable<Types> && ...));

    constexpr JoyTuple& operator=(JoyTuple&& other) noexcept(noexcept(this->assign(JoyUtility::move(other))))
        requires (borrowed && Storage::template assignable<JoyTuple>);

    template <JoyUtility::Detail::ProductSource P>
        requires (!JoyUtility::same<JoyUtility::remove_cvref_t<P>, JoyTuple> && JoyUtility::remove_cvref_t<P>::size() == sizeof...(Types)
            && Storage::template assignable<P>)
    constexpr JoyTuple& operator=(P&& source) noexcept(noexcept(this->assign(JoyUtility::forward<P>(source))))
    {
        this->assign(JoyUtility::forward<P>(source));
        return *this;
    }

    constexpr void swap(JoyTuple& other) noexcept(safe_swap)
        requires (JoyUtility::Detail::ElementSwappable<Types> && ...);
};

namespace JoyUtility::Detail
{
    template <JoyUtility::ProductElement... Types>
    inline constexpr bool is_tuple<JoyTuple<Types...>> = true;
}

template <typename... Types>
JoyTuple(Types...) -> JoyTuple<Types...>;
template <JoyPairElement A, JoyPairElement B>
JoyTuple(JoyPair<A, B>) -> JoyTuple<A, B>;
template <JoyUtility::ProductElement A, JoyUtility::ProductElement B>
JoyPair(JoyTuple<A, B>) -> JoyPair<A, B>;

#include "JoyTuple.tpp"
#endif
