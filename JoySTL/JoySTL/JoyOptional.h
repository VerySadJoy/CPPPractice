#ifndef JOYOPTIONAL_H
#define JOYOPTIONAL_H

#include "JoyUtility.h"

namespace JoyUtility
{
    struct NullOpt
    {
        explicit constexpr NullOpt(int) noexcept {}
    };
    inline constexpr NullOpt nullopt{ 0 };

    template <typename T> struct InPlaceType { using type = T; };
    template <typename T> inline constexpr InPlaceType<T> in_place_type{};

    namespace Detail
    {
        template <typename T> inline constexpr bool optional_tag = same<T, NullOpt>;
        template <typename T> inline constexpr bool optional_tag<InPlaceType<T>> = true;

        // 정확히 맞는 타입이 없을 때만 변환 후보를 찾음. 눈치껏 실수를 정수로 잘라먹는 건 금지
        template <typename T, typename Arg>
        concept OptionalConversion = !Arithmetic<T> && Constructible<T, Arg> && ImplicitlyConvertible<Arg, T>;

        // emplace<int>(엄청 큰 실수)도 숫자 다이어트 시켜주면 안 됨
        template <typename T, typename... Args>
        concept OptionalConstructible = Constructible<T, Args...> && (!Arithmetic<T> || requires(Args&&... args)
        {
            T{ JoyUtility::forward<Args>(args)... };
        });

        template <typename T>
        concept OptionalComparable = requires(const T& a, const T& b)
        {
            bool(a == b);
        };

        template <typename Arg, typename... Types> struct OptionalPick;
        template <typename Arg> struct OptionalPick<Arg>
        {
            using type = void;
        };
        template <typename Arg, typename Head, typename... Tail>
        struct OptionalPick<Arg, Head, Tail...> : OptionalPick<Arg, Tail...> {};

        template <typename Arg, typename Head, typename... Tail>
            requires OptionalConversion<Head, Arg>
        struct OptionalPick<Arg, Head, Tail...>
        {
            using type = Head;
        };

        template <typename Arg, typename... Types>
        constexpr auto select_optional() noexcept
        {
            using T = remove_cv_t<remove_reference_t<Arg>>;
            if constexpr (OneOf<T, Types...>)
            {
                return InPlaceType<T>{};
            }
            else if constexpr ((size_type(0) + ... + size_type(OptionalConversion<Types, Arg>)) == 1)
            {
                return InPlaceType<typename OptionalPick<Arg, Types...>::type>{};
            }
            else
            {
                return InPlaceType<void>{};
            }
        }

        template <typename... Types> struct OptionalDefault
        {
            using type = void;
        };
        template <typename T> struct OptionalDefault<T>
        {
            using type = T;
        };

        template <bool Small> struct OptionalTag { using type = size_type; };
        template <> struct OptionalTag<true> { using type = unsigned char; };

        // 빈 방에 입주자부터 만들어 놓으면 Optional이 아니라 강제 입주임
        template <typename... Types> union OptionalSlot;
        template <> union OptionalSlot<> {};

        template <typename Head, typename... Tail>
        union OptionalSlot<Head, Tail...>
        {
            unsigned char vacant;
            Head head;
            OptionalSlot<Tail...> tail;

            constexpr OptionalSlot() noexcept : vacant(0) {}
            constexpr ~OptionalSlot() noexcept {}

            template <typename... Args>
            constexpr OptionalSlot(InPlaceType<Head>, Args&&... args) noexcept(NothrowConstructible<Head, Args...>)
                : head(JoyUtility::forward<Args>(args)...)
            {
            }
            template <typename T, typename... Args>
                requires (!same<T, Head>)
            constexpr OptionalSlot(InPlaceType<T> tag, Args&&... args) noexcept(NothrowConstructible<T, Args...>)
                : tail(tag, JoyUtility::forward<Args>(args)...)
            {
            }

            template <typename T>
            constexpr T& get() noexcept
            {
                if constexpr (same<T, Head>)
                {
                    return head;
                }
                else
                {
                    return tail.template get<T>();
                }
            }
            template <typename T>
            constexpr const T& get() const noexcept
            {
                if constexpr (same<T, Head>)
                {
                    return head;
                }
                else
                {
                    return tail.template get<T>();
                }
            }
        };
    }
}

template <typename T>
concept JoyOptionalElement = JoyUtility::unqualified<T> && JoyUtility::NothrowDestructible<T>
    && !JoyUtility::Detail::optional_tag<T>;

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
class JoyOptional
{
public:
    using size_type = JoyUtility::size_type;
    using value_type = typename JoyUtility::Detail::OptionalDefault<Types...>::type;
    static constexpr size_type npos = static_cast<size_type>(-1);
    static constexpr size_type type_count = sizeof...(Types);

private:
    using Slot = JoyUtility::Detail::OptionalSlot<Types...>;
    template <typename T>
    static constexpr bool relocatable = JoyUtility::NothrowConstructible<T, T&&> || JoyUtility::NothrowCopyConstructible<T>;

    // 이삿짐이 폭발할 수 있는 타입만 옆방까지 예약함
    static constexpr size_type banks = (relocatable<Types> && ...) ? 1 : 2;
    using Tag = typename JoyUtility::Detail::OptionalTag<(type_count * banks < 255)>::type;
    static constexpr Tag busy = static_cast<Tag>(-1);
    static constexpr bool copyable = (JoyUtility::CopyConstructible<Types> && ...);
    static constexpr bool movable = ((JoyUtility::MoveConstructible<Types> || JoyUtility::CopyConstructible<Types>) && ...);
    static constexpr bool safe_move = banks == 1;
    static constexpr bool safe_copy = (JoyUtility::NothrowCopyConstructible<Types> && ...);

    template <typename T>
    static constexpr size_type id = JoyUtility::Detail::type_index<T, Types...>();
    template <typename Arg>
    using Selected = typename decltype(JoyUtility::Detail::select_optional<Arg, Types...>())::type;

    Tag _state = 0;
    Slot _slots[banks];

    static constexpr size_type bank(Tag state) noexcept;
    static constexpr size_type active(Tag state) noexcept;
    constexpr Tag checked() const noexcept;
    constexpr void destroy(Tag state) noexcept;

    struct Change
    {
        JoyOptional& owner;
        Tag state;

        constexpr explicit Change(JoyOptional& target) noexcept : owner(target), state(target.checked())
        {
            // 생성자나 소멸자가 다시 들어와서 공사 중인 집을 철거하면 안 됨
            owner._state = busy;
        }
        constexpr ~Change() noexcept
        {
            owner._state = state;
        }
        Change(const Change&) = delete;
        Change& operator=(const Change&) = delete;
    };

    template <typename T, typename... Args>
    T& replace(Args&&... args) noexcept(JoyUtility::NothrowConstructible<T, Args...>);

    template <typename T>
    void check_borrow(Tag state, const T& next) const noexcept;

    template <typename T, typename V>
    void assign(V&& value) noexcept(JoyUtility::NothrowConstructible<T, V&&>);

    template <typename F>
    static constexpr void dispatch(size_type index, F&& fn);

    void copy_from(const JoyOptional& other) noexcept(safe_copy) requires copyable;
    void move_from(JoyOptional& other) noexcept(safe_move) requires movable;

public:
    constexpr JoyOptional() noexcept = default;
    constexpr JoyOptional(JoyUtility::NullOpt) noexcept {}

    template <typename T, typename... Args>
        requires JoyUtility::OneOf<T, Types...> && JoyUtility::Detail::OptionalConstructible<T, Args...>
    explicit constexpr JoyOptional(JoyUtility::InPlaceType<T> tag, Args&&... args) noexcept(JoyUtility::NothrowConstructible<T, Args...>)
        : _state(busy), _slots{ Slot(tag, JoyUtility::forward<Args>(args)...) }
    {
        _state = static_cast<Tag>(id<T> + 1);
    }

    template <typename V>
        requires (!JoyUtility::same<JoyUtility::remove_cv_t<JoyUtility::remove_reference_t<V>>, JoyOptional>
            && JoyUtility::OneOf<Selected<V&&>, Types...> && JoyUtility::Constructible<Selected<V&&>, V&&>)
    constexpr JoyOptional(V&& value) noexcept(JoyUtility::NothrowConstructible<Selected<V&&>, V&&>)
        : JoyOptional(JoyUtility::in_place_type<Selected<V&&>>, JoyUtility::forward<V>(value))
    {
    }

    JoyOptional(const JoyOptional& other) noexcept(safe_copy) requires copyable;
    JoyOptional(JoyOptional&& other) noexcept(safe_move) requires movable;
    constexpr ~JoyOptional() noexcept;

    JoyOptional& operator=(const JoyOptional& other) noexcept(safe_copy) requires copyable;
    JoyOptional& operator=(JoyOptional&& other) noexcept(safe_move) requires movable;
    constexpr JoyOptional& operator=(JoyUtility::NullOpt) noexcept;

    template <typename V>
        requires (!JoyUtility::same<JoyUtility::remove_cv_t<JoyUtility::remove_reference_t<V>>, JoyOptional>
            && JoyUtility::OneOf<Selected<V&&>, Types...> && JoyUtility::Constructible<Selected<V&&>, V&&>)
    JoyOptional& operator=(V&& value) noexcept(JoyUtility::NothrowConstructible<Selected<V&&>, V&&>)
    {
        assign<Selected<V&&>>(JoyUtility::forward<V>(value));
        return *this;
    }

    constexpr bool has_value() const noexcept;
    constexpr bool empty() const noexcept;
    constexpr explicit operator bool() const noexcept;
    constexpr size_type index() const noexcept;
    constexpr bool operator==(JoyUtility::NullOpt) const noexcept { return empty(); }
    constexpr bool operator==(const JoyOptional& other) const
        requires (JoyUtility::Detail::OptionalComparable<Types> && ...);

    template <typename T> requires JoyUtility::OneOf<T, Types...>
    constexpr bool holds() const noexcept
    {
        return index() == id<T>;
    }

    template <typename T = value_type, typename... Args>
        requires JoyUtility::OneOf<T, Types...> && JoyUtility::Detail::OptionalConstructible<T, Args...>
    T& emplace(Args&&... args) & noexcept(JoyUtility::NothrowConstructible<T, Args...>)
    {
        return replace<T>(JoyUtility::forward<Args>(args)...);
    }

    constexpr void reset() noexcept;
    void swap(JoyOptional& other) noexcept requires safe_move;

    template <typename T = value_type> requires JoyUtility::OneOf<T, Types...>
    constexpr const T& get() const& noexcept
    {
        const Tag state = checked();
        JoyUtility::require<JoyUtility::EmptyContainer>(state != 0);
        JoyUtility::require<JoyUtility::InvalidArgument>(active(state) == id<T>);
        return _slots[bank(state)].template get<T>();
    }

    template <typename T = value_type> requires JoyUtility::OneOf<T, Types...>
    constexpr T& get() & noexcept
    {
        return const_cast<T&>(static_cast<const JoyOptional&>(*this).template get<T>());
    }

    template <typename T = value_type> const T& get() const&& = delete;

    template <typename T = value_type> requires JoyUtility::OneOf<T, Types...>
    T* get_if() & noexcept
    {
        const Tag state = checked();
        // union과 활성 멤버는 주소가 같음. 수상한 operator&한테 길 물어볼 필요 없음
        return active(state) == id<T> ? reinterpret_cast<T*>(&_slots[bank(state)]) : nullptr;
    }

    template <typename T = value_type> requires JoyUtility::OneOf<T, Types...>
    const T* get_if() const& noexcept
    {
        const Tag state = checked();
        return active(state) == id<T> ? reinterpret_cast<const T*>(&_slots[bank(state)]) : nullptr;
    }

    template <typename T = value_type> const T* get_if() const&& = delete;

    constexpr decltype(auto) value() & noexcept requires (type_count == 1) { return get(); }
    constexpr decltype(auto) value() const& noexcept requires (type_count == 1) { return get(); }
    void value() const&& = delete;

    constexpr decltype(auto) operator*() & noexcept requires (type_count == 1) { return get(); }
    constexpr decltype(auto) operator*() const& noexcept requires (type_count == 1) { return get(); }
    void operator*() const&& = delete;

    value_type* operator->() & noexcept requires (type_count == 1);
    const value_type* operator->() const& noexcept requires (type_count == 1);
    void operator->() const&& = delete;

    template <typename T = value_type, typename V>
        requires JoyUtility::OneOf<T, Types...> && JoyUtility::CopyConstructible<T> && JoyUtility::Detail::OptionalConstructible<T, V&&>
    constexpr T value_or(V&& fallback) const& noexcept(JoyUtility::NothrowCopyConstructible<T> && JoyUtility::NothrowConstructible<T, V&&>)
    {
        return holds<T>() ? T(get<T>()) : T(JoyUtility::forward<V>(fallback));
    }

    template <typename T = value_type, typename V>
        requires JoyUtility::OneOf<T, Types...> && JoyUtility::MoveConstructible<T> && JoyUtility::Detail::OptionalConstructible<T, V&&>
    constexpr T value_or(V&& fallback) && noexcept(JoyUtility::NothrowConstructible<T, T&&> && JoyUtility::NothrowConstructible<T, V&&>)
    {
        return holds<T>() ? T(JoyUtility::move(get<T>())) : T(JoyUtility::forward<V>(fallback));
    }
};

template <typename T>
JoyOptional(T) -> JoyOptional<T>;

#include "JoyOptional.tpp"
#endif
