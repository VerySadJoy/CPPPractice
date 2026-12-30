#ifndef JOYSPAN_H
#define JOYSPAN_H

#include "JoyUtility.h"

namespace JoyUtility::Detail
{
    inline constexpr size_type dynamic_extent = static_cast<size_type>(-1);

    // 고정 길이는 타입에 들어 있으니 객체마다 저장할 필요 없음
    template <size_type Extent>
    struct SpanSize
    {
        static constexpr size_type _size = Extent;

        constexpr explicit SpanSize(size_type count) noexcept
        {
            JoyUtility::require<JoyUtility::LengthError>(count == Extent);
        }
    };

    template <>
    struct SpanSize<dynamic_extent>
    {
        size_type _size;

        constexpr explicit SpanSize(size_type count) noexcept : _size(count)
        {
        }
    };

    template <typename T> struct SpanPointer {};
    template <typename T> struct SpanPointer<T*>
    {
        using type = T;
    };

    // 파생 타입 배열을 부모 타입 간격으로 순회하면 엉뚱한 주소를 읽게 됨
    template <typename From, typename To>
    concept SpanCompatible = same<remove_cv_t<From>, remove_cv_t<To>> && requires(From* ptr)
    {
        static_cast<To*>(ptr);
    };

    template <typename P, typename T>
    concept SpanAddress = SpanCompatible<typename SpanPointer<remove_cv_t<remove_reference_t<P>>>::type, T>
        || same<remove_cv_t<remove_reference_t<P>>, decltype(nullptr)>;

    template <typename T>
    inline constexpr bool is_span = false;

    template <typename R>
    concept SpanSource = !is_span<remove_cv_t<R>> && requires(R& source)
    {
        { source.size() } noexcept -> SameAs<size_type>;
        { source.data() } noexcept;
        typename SpanPointer<decltype(source.data())>::type;
    };

    template <typename R, typename T>
    concept SpanSourceFor = SpanSource<R> && requires(R& source)
    {
        requires SpanAddress<decltype(source.data()), T>;
    };
}

template <typename T>
concept JoySpanElement = requires
{
    sizeof(T);
    typename JoyUtility::Detail::SpanPointer<T*>::type;
};

// 메모리는 원본 소유임. 원본이 사라지거나 재할당되면 뷰도 못 씀
template <JoySpanElement T, JoyUtility::size_type Extent = JoyUtility::Detail::dynamic_extent>
class JoySpan : private JoyUtility::Detail::SpanSize<Extent>
{
public:
    using element_type = T;
    using value_type = JoyUtility::remove_cv_t<T>;
    using size_type = JoyUtility::size_type;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;
    using iterator = pointer;
    using const_iterator = const_pointer;

    static constexpr size_type dynamic_extent = JoyUtility::Detail::dynamic_extent;
    static constexpr size_type extent = Extent;
    static constexpr size_type max_size() noexcept
    {
        return dynamic_extent / 2 / sizeof(T);
    }
    static_assert(Extent == dynamic_extent || Extent <= max_size());

private:
    using Size = JoyUtility::Detail::SpanSize<Extent>;
    pointer _data = nullptr;

    template <JoySpanElement, size_type> friend class JoySpan;
    struct Slice {};
    constexpr JoySpan(Slice, pointer data, size_type count) noexcept;

    void check_address() const noexcept;
    constexpr pointer offset(size_type index) const noexcept;

public:
    constexpr JoySpan() noexcept requires (Extent == 0 || Extent == dynamic_extent);

    template <typename U, size_type N>
    JoySpan(U (&&)[N]) = delete;
    template <typename U, size_type N, JoyUtility::Integer Count>
    JoySpan(U (&&)[N], Count) = delete;

    template <typename U, size_type N>
        requires JoyUtility::Detail::SpanCompatible<U, T> && (Extent == dynamic_extent || Extent == N)
    constexpr JoySpan(U (&array)[N]) noexcept : Size(N), _data(array)
    {
    }

    template <typename U, size_type N, JoyUtility::Integer Count>
        requires JoyUtility::Detail::SpanCompatible<U, T> && (Extent == dynamic_extent || Extent <= N)
    constexpr JoySpan(U (&array)[N], Count count) noexcept : Size(static_cast<size_type>(count)), _data(array)
    {
        JoyUtility::require<JoyUtility::OutOfRange>(size() <= N);
    }

    template <typename P, JoyUtility::Integer Count>
        requires JoyUtility::Detail::SpanAddress<P, T>
    JoySpan(P&& data, Count count) noexcept : Size(static_cast<size_type>(count)), _data(data)
    {
        check_address();
    }

    // R&만 쓰면 const 임시 객체가 붙을 수 있어 실제 lvalue인지 확인함
    template <typename R>
        requires JoyUtility::is_lvalue_reference<R> && JoyUtility::Detail::SpanSourceFor<JoyUtility::remove_reference_t<R>, T>
    explicit(Extent != dynamic_extent) JoySpan(R&& source) noexcept : JoySpan(source.data(), source.size())
    {
    }

    template <JoySpanElement U, size_type N>
        requires JoyUtility::Detail::SpanCompatible<U, T> && (Extent == dynamic_extent || N == dynamic_extent || Extent == N)
    explicit(Extent != dynamic_extent && N == dynamic_extent) constexpr JoySpan(const JoySpan<U, N>& other) noexcept : Size(other.size()), _data(other.data())
    {
    }

    // 뷰 자체가 const여도 원소는 바꿀 수 있음. 읽기 전용은 JoySpan<const T>로 씀
    constexpr reference operator[](JoyUtility::Integer auto index) const noexcept;
    constexpr reference at(JoyUtility::Integer auto index) const noexcept;
    constexpr reference front() const noexcept;
    constexpr reference back() const noexcept;

    constexpr pointer data() const noexcept;
    constexpr size_type size() const noexcept;
    constexpr size_type size_bytes() const noexcept;
    constexpr bool empty() const noexcept;

    constexpr JoySpan<T> first(JoyUtility::Integer auto count) const noexcept;
    constexpr JoySpan<T> last(JoyUtility::Integer auto count) const noexcept;
    constexpr JoySpan<T> subspan(JoyUtility::Integer auto index) const noexcept;
    constexpr JoySpan<T> subspan(JoyUtility::Integer auto index, JoyUtility::Integer auto count) const noexcept;

    template <size_type Count> requires (Count <= Extent && Count <= max_size())
    constexpr JoySpan<T, Count> first() const noexcept
    {
        return subspan<0, Count>();
    }
    template <size_type Count> requires (Count <= Extent && Count <= max_size())
    constexpr JoySpan<T, Count> last() const noexcept
    {
        JoyUtility::require<JoyUtility::OutOfRange>(Count <= size());
        return { typename JoySpan<T, Count>::Slice{}, offset(size() - Count), Count };
    }
    template <size_type Index, size_type Count = dynamic_extent>
        requires (Index <= Extent && Index <= max_size() && (Count == dynamic_extent || (Count <= Extent - Index && Count <= max_size() - Index)))
    constexpr auto subspan() const noexcept
    {
        constexpr size_type result = Count != dynamic_extent ? Count : Extent == dynamic_extent ? dynamic_extent : Extent - Index;
        JoyUtility::require<JoyUtility::OutOfRange>(Index <= size());
        const size_type remaining = size() - Index;
        JoyUtility::require<JoyUtility::OutOfRange>(Count == dynamic_extent || Count <= remaining);
        return JoySpan<T, result>(typename JoySpan<T, result>::Slice{}, offset(Index), Count == dynamic_extent ? remaining : Count);
    }

    constexpr void remove_prefix(JoyUtility::Integer auto count) noexcept requires (Extent == dynamic_extent);
    constexpr void remove_suffix(JoyUtility::Integer auto count) noexcept requires (Extent == dynamic_extent);
    constexpr void swap(JoySpan& other) noexcept;

    constexpr iterator begin() const noexcept;
    constexpr iterator end() const noexcept;
    constexpr const_iterator cbegin() const noexcept;
    constexpr const_iterator cend() const noexcept;
};

namespace JoyUtility::Detail
{
    template <JoySpanElement T, size_type N>
    inline constexpr bool is_span<JoySpan<T, N>> = true;
    template <JoySpanElement T, size_type N>
    inline constexpr bool borrows_buffer<JoySpan<T, N>> = true;
}

template <typename T, JoyUtility::size_type N>
JoySpan(T (&)[N]) -> JoySpan<T, N>;
template <typename T, JoyUtility::Integer Count>
JoySpan(T*, Count) -> JoySpan<T>;
template <JoyUtility::Detail::SpanSource R>
JoySpan(R& source) -> JoySpan<typename JoyUtility::Detail::SpanPointer<decltype(source.data())>::type>;

static_assert(sizeof(JoySpan<int>) == 16);
static_assert(sizeof(JoySpan<int, 4>) == 8);

#include "JoySpan.tpp"
#endif
