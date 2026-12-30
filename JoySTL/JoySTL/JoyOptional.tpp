#ifndef JOYOPTIONAL_TPP
#define JOYOPTIONAL_TPP

#include "JoyOptional.h"

// --------------------------------------------------------- 상태 관리 시작 ---------------------------------------------------------

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr auto JoyOptional<Types...>::bank(Tag state) noexcept -> size_type
{
    if constexpr (banks == 1)
    {
        return 0;
    }
    else
    {
        return state > type_count;
    }
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr auto JoyOptional<Types...>::active(Tag state) noexcept -> size_type
{
    // 0은 빈 방이라 unsigned에서 1을 빼면 npos가 됨
    return static_cast<size_type>(state) - 1 - bank(state) * type_count;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr auto JoyOptional<Types...>::checked() const noexcept -> Tag
{
    JoyUtility::require<JoyUtility::InvariantViolation>(_state <= type_count * banks);
    return _state;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
template <typename F>
constexpr void JoyOptional<Types...>::dispatch(size_type index, F&& fn)
{
    // 맞는 타입 하나만 호출함. 전원 소집하면 나머지는 유령임
    const bool found = ((index == id<Types> && (fn.template operator()<Types>(), true)) || ...);
    JoyUtility::require<JoyUtility::InvariantViolation>(found);
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr void JoyOptional<Types...>::destroy(Tag state) noexcept
{
    if (state)
    {
        dispatch(active(state), [this, state]<typename T>()
        {
            _slots[bank(state)].template get<T>().~T();
        });
    }
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr void JoyOptional<Types...>::reset() noexcept
{
    Change change(*this);
    destroy(change.state);
    change.state = 0;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr JoyOptional<Types...>::~JoyOptional() noexcept
{
    const Tag state = checked();
    _state = busy;
    destroy(state);
}

// --------------------------------------------------------- 생성 및 교체 시작 ---------------------------------------------------------

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
template <typename T>
void JoyOptional<Types...>::check_borrow(Tag state, const T& next) const noexcept
{
    if constexpr (JoyUtility::Detail::borrows_buffer<T>)
    {
        if (!state || !next.data())
        {
            return;
        }

        // 집주인을 철거하고 그 집 주소만 남기면 뷰가 아니라 유적지임
        const size_type address = reinterpret_cast<size_type>(next.data());
        const size_type local = reinterpret_cast<size_type>(&_slots[bank(state)]);
        JoyUtility::require<JoyUtility::InvalidArgument>(address < local || address - local >= sizeof(Slot));
        dispatch(active(state), [this, state, address]<typename Old>()
        {
            if constexpr (JoyUtility::Detail::owns_buffer<Old>)
            {
                const Old& owner = _slots[bank(state)].template get<Old>();
                const size_type base = reinterpret_cast<size_type>(owner.data());
                const size_type bytes = owner.capacity() * sizeof(typename Old::value_type);
                JoyUtility::require<JoyUtility::InvalidArgument>(address < base || address - base > bytes);
            }
        });
    }
}

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
template <typename T, typename V>
void JoyOptional<Types...>::assign(V&& value) noexcept(JoyUtility::NothrowConstructible<T, V&&>)
{
    // 같은 집주인이면 버퍼까지 새로 계약할 필요 없음
    if constexpr (JoyUtility::Detail::owns_buffer<T>
        && requires(T& dest) { dest = JoyUtility::forward<V>(value); }
        && (!JoyUtility::NothrowConstructible<T, V&&> || requires(T& dest) { { dest = JoyUtility::forward<V>(value) } noexcept; }))
    {
        if (holds<T>())
        {
            Change change(*this);
            _slots[bank(change.state)].template get<T>() = JoyUtility::forward<V>(value);
            return;
        }
    }
    replace<T>(JoyUtility::forward<V>(value));
}

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
template <typename T, typename... Args>
T& JoyOptional<Types...>::replace(Args&&... args) noexcept(JoyUtility::NothrowConstructible<T, Args...>)
{
    Change change(*this);
    const size_type target = change.state && banks == 2 ? 1 - bank(change.state) : 0;
    Slot* dest = &_slots[target];

    if constexpr (banks == 1)
    {
        if (change.state)
        {
            // emplace(value())도 가능하니 원본을 먼저 철거하면 셀프 재개발 대참사임
            T temp(JoyUtility::forward<Args>(args)...);
            check_borrow(change.state, temp);
            destroy(change.state);
            ::new (JoyUtility::Placement{}, static_cast<void*>(dest)) Slot(JoyUtility::in_place_type<T>, JoyUtility::move_if_noexcept(temp));
            change.state = static_cast<Tag>(1 + id<T>);
            return dest->template get<T>();
        }
    }
    if constexpr (JoyUtility::NothrowConstructible<T, Args...>)
    {
        ::new (JoyUtility::Placement{}, static_cast<void*>(dest)) Slot(JoyUtility::in_place_type<T>, JoyUtility::forward<Args>(args)...);
    }
    else
    {
        try
        {
            ::new (JoyUtility::Placement{}, static_cast<void*>(dest)) Slot(JoyUtility::in_place_type<T>, JoyUtility::forward<Args>(args)...);
        }
        catch (...)
        {
            // 생성이 중단된 union도 나중에 소멸자가 호출되니 빈 방은 복구함
            ::new (JoyUtility::Placement{}, static_cast<void*>(dest)) Slot();
            throw;
        }
    }
    check_borrow(change.state, dest->template get<T>());
    destroy(change.state);

    change.state = static_cast<Tag>(1 + id<T> + target * type_count);
    return dest->template get<T>();
}

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
void JoyOptional<Types...>::copy_from(const JoyOptional& other) noexcept(safe_copy) requires copyable
{
    const Tag state = other.checked();
    if (!state)
    {
        reset();
        return;
    }
    dispatch(active(state), [this, &other, state]<typename T>()
    {
        assign<T>(other._slots[bank(state)].template get<T>());
    });
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
void JoyOptional<Types...>::move_from(JoyOptional& other) noexcept(safe_move) requires movable
{
    Change source(other);
    if (!source.state)
    {
        reset();
        return;
    }
    dispatch(active(source.state), [this, &other, &source]<typename T>()
    {
        T& value = other._slots[bank(source.state)].template get<T>();
        assign<T>(JoyUtility::move_if_noexcept(value));
    });
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
JoyOptional<Types...>::JoyOptional(const JoyOptional& other) noexcept(safe_copy) requires copyable
{
    copy_from(other);
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
JoyOptional<Types...>::JoyOptional(JoyOptional&& other) noexcept(safe_move) requires movable
{
    move_from(other);
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
auto JoyOptional<Types...>::operator=(const JoyOptional& other) noexcept(safe_copy) -> JoyOptional& requires copyable
{
    if (this != &other)
    {
        copy_from(other);
    }
    return *this;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
auto JoyOptional<Types...>::operator=(JoyOptional&& other) noexcept(safe_move) -> JoyOptional& requires movable
{
    if (this != &other)
    {
        move_from(other);
    }
    return *this;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr auto JoyOptional<Types...>::operator=(JoyUtility::NullOpt) noexcept -> JoyOptional&
{
    reset();
    return *this;
}

// --------------------------------------------------------- 원소 접근 시작 ---------------------------------------------------------

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr bool JoyOptional<Types...>::has_value() const noexcept
{
    return checked() != 0;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr bool JoyOptional<Types...>::empty() const noexcept
{
    return !has_value();
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr JoyOptional<Types...>::operator bool() const noexcept
{
    return has_value();
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr auto JoyOptional<Types...>::index() const noexcept -> size_type
{
    return active(checked());
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
constexpr bool JoyOptional<Types...>::operator==(const JoyOptional& other) const
    requires (JoyUtility::Detail::OptionalComparable<Types> && ...)
{
    const Tag left = checked();
    const Tag right = other.checked();
    if (active(left) != active(right))
    {
        return false;
    }
    if (!left)
    {
        return true;
    }

    bool equal = false;
    dispatch(active(left), [this, &other, left, right, &equal]<typename T>()
    {
        equal = bool(_slots[bank(left)].template get<T>() == other._slots[bank(right)].template get<T>());
    });
    return equal;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
auto JoyOptional<Types...>::operator->() & noexcept -> value_type* requires (type_count == 1)
{
    value_type* result = get_if();
    JoyUtility::require<JoyUtility::EmptyContainer>(result != nullptr);
    return result;
}
template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
auto JoyOptional<Types...>::operator->() const& noexcept -> const value_type* requires (type_count == 1)
{
    const value_type* result = get_if();
    JoyUtility::require<JoyUtility::EmptyContainer>(result != nullptr);
    return result;
}

// --------------------------------------------------------- 교환 시작 ---------------------------------------------------------

template <JoyOptionalElement... Types>
    requires (sizeof...(Types) > 0 && JoyUtility::Detail::unique_types<Types...>)
void JoyOptional<Types...>::swap(JoyOptional& other) noexcept requires safe_move
{
    if (this == &other)
    {
        return;
    }

    const Tag left = checked();
    const Tag right = other.checked();
    if (!left || !right)
    {
        if (left)
        {
            other.move_from(*this);
            reset();
        }
        else if (right)
        {
            move_from(other);
            other.reset();
        }
        return;
    }

    if (left == right)
    {
        bool swapped = false;
        dispatch(active(left), [this, &other, &swapped]<typename T>()
        {
            // 벡터끼리는 짐을 나를 필요 없이 집문서만 교환하면 됨
            if constexpr (JoyUtility::Arithmetic<T>)
            {
                JoyUtility::swap(_slots[0].template get<T>(), other._slots[0].template get<T>());
                swapped = true;
            }
            else if constexpr (requires(T& a, T& b) { { a.swap(b) } noexcept; })
            {
                Change a(*this);
                Change b(other);
                _slots[0].template get<T>().swap(other._slots[0].template get<T>());
                swapped = true;
            }
        });
        if (swapped)
        {
            return;
        }
    }

    if constexpr ((JoyUtility::Detail::borrows_buffer<Types> || ...))
    {
        dispatch(active(left), [this, &other, right]<typename T>()
        {
            other.check_borrow(right, _slots[0].template get<T>());
        });
        dispatch(active(right), [this, &other, left]<typename T>()
        {
            check_borrow(left, other._slots[0].template get<T>());
        });
    }

    JoyOptional temp(JoyUtility::move(*this));
    move_from(other);
    other.move_from(temp);
}

namespace JoyUtility
{
    template <typename T, typename... Args>
        requires JoyOptionalElement<T> && Detail::OptionalConstructible<T, Args...>
    constexpr auto make_optional(Args&&... args) noexcept(NothrowConstructible<T, Args...>) -> JoyOptional<T>
    {
        return JoyOptional<T>(in_place_type<T>, JoyUtility::forward<Args>(args)...);
    }

    template <typename... Types>
    void swap(JoyOptional<Types...>& a, JoyOptional<Types...>& b) noexcept
        requires requires { a.swap(b); }
    {
        a.swap(b);
    }

    // 안전한 교환이 막혔는데 일반 swap으로 뒷문 입장하면 반칙임
    template <typename... Types>
    void swap(JoyOptional<Types...>&, JoyOptional<Types...>&) = delete;
}

#endif
