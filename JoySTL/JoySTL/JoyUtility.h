#ifndef JOYUTILITY_H
#define JOYUTILITY_H

#include "JoyContract.h"

// 오직 C++ 20과 64비트에서만 작동할 예정
// 표준 헤더를 사용하는 것은 Java스러운 행동이니 C++가 물아일체가 되기 위해 지양하나
// 필수적인 경우에는 사용한다
namespace JoyUtility
{
    using size_type = decltype(sizeof(0));

    // 죽어! 32비트 환경은 죽어!
    static_assert(sizeof(void*) == 8, "Die! Die! Die! Your Pointer Bad! Die! Die! Die!");
    static_assert(sizeof(size_type) >= sizeof(void*));

    // 표준 placement new와 구별하기 위한 친구
    // 아무런 데이터를 저장하지 않고 오버로드 구분에만 사용!
    struct Placement {};
}

// 메모리를 새로 할당하지 않고 전달받은 주소를 그대로 반환
// operator new의 역할은 메모리 확보이고, 객체 생성은 new 표현식이 담당
inline void* operator new(JoyUtility::size_type, JoyUtility::Placement, void* address) noexcept
{
    return address;
}
// placement new로 객체를 생성하던 도중 생성자가 예외를 던지면
// 대응하는 placement delete가 호출
// 내가 직접 확보한 메모리가 아니므로 여기서는 아무것도 해제하지 않는다.
// 메모리 주인에게 책임을 떠넘기자!
inline void operator delete(void*, JoyUtility::Placement, void*) noexcept
{
}

// 표준 라이브러리 헤더 하나도 안 가져오는 원시인용 공용 공구함.
namespace JoyUtility
{
    // --------------------------------------------------------- 타입 특성 ---------------------------------------------------------

    // T 자체에 const 또는 volatile 한정자가 붙어 있는지 검사한
    // 포인터가 가리키는 대상의 한정자까지 검사까지는 무리다요
    template <typename T> inline constexpr bool unqualified = true;
    template <typename T> inline constexpr bool unqualified<const T> = false;
    template <typename T> inline constexpr bool unqualified<volatile T> = false;
    template <typename T> inline constexpr bool unqualified<const volatile T> = false;
    // T, T&, T&& 중 어떤 것이 들어와도 참조를 제거한 타입을 얻기
    // const, volatile 등은 제거 X
    template <typename T> struct RemoveReference
    {
        using type = T;
    };
    template <typename T> struct RemoveReference<T&>
    {
        using type = T;
    };
    template <typename T> struct RemoveReference<T&&>
    {
        using type = T;
    };
    template <typename T> using remove_reference_t = typename RemoveReference<T>::type;
    template <typename T> struct RemoveCV
    {
        using type = T;
    };
    template <typename T> struct RemoveCV<const T> : RemoveCV<T> {};
    template <typename T> struct RemoveCV<volatile T> : RemoveCV<T> {};
    template <typename T> struct RemoveCV<const volatile T> : RemoveCV<T> {};
    template <typename T> using remove_cv_t = typename RemoveCV<T>::type;
    template <typename T>
    inline constexpr bool is_lvalue_reference = false;
    template <typename T>
    inline constexpr bool is_lvalue_reference<T&> = true;

    // --------------------------------------------------------- 값 범주 변환 ---------------------------------------------------------

    // 전달받은 인자의 원래 참조 타입을 복원
    // T가 U&라면 T&&는 참조 축약에 의해 U&.
    // T가 U 또는 U&&라면 T&&는 U&&.
    // 함수 매개변수에 이름이 붙는 순간 표현식은 lvalue가 되므로
    // 원래의 값 범주를 다음 함수에 전달하려면 변환이 필요
    template <typename T>
    constexpr T&& forward(remove_reference_t<T>& value) noexcept
    {
        return static_cast<T&&>(value);
    }
    // rvalue를 전달받는 오버로드.
    // rvalue를 강제로 lvalue reference로 전달하는 잘못된 사용을 차단
    template <typename T>
        requires (!is_lvalue_reference<T>)
    constexpr T&& forward(remove_reference_t<T>&& value) noexcept
    {
        return static_cast<T&&>(value);
    }
    // const lvalue reference는 rvalue에도 바인딩될 수 있다는 사실을 찾아냄
    template <typename T>
        requires is_lvalue_reference<T>
    constexpr T&& forward(remove_reference_t<T>&&) = delete;
    // 기존 참조를 제거하고 무조건 rvalue reference로 변환
    // 실제로 객체를 이동시키는 함수는 아님! 충격 반전!
    // 이동 생성자나 이동 대입 연산자가 호출될 기회를 만들어줄 뿐
    template <typename T>
    constexpr remove_reference_t<T>&& move(T&& value) noexcept
    {
        return static_cast<remove_reference_t<T>&&>(value);
    }

    // --------------------------------------------------------- 타입 제약 ---------------------------------------------------------

    template <typename T, typename U>
    inline constexpr bool same = false;

    template <typename T>
    inline constexpr bool same<T, T> = true;

    template <typename T, typename U>
    concept SameAs = same<T, U>;

    namespace Detail
    {
        template <typename T>
        void accept(T) noexcept;

        // data()가 있다고 다 집주인은 아님. 소유권은 당사자가 직접 신고함
        template <typename T> inline constexpr bool owns_buffer = false;
        template <typename T> inline constexpr bool borrows_buffer = false;
    }

    // 암묵적 변환이 되는지만 물어봄. 면접이라 출근은 안 함
    template <typename From, typename To>
    concept ImplicitlyConvertible = requires(From&& value)
    {
        Detail::accept<To>(JoyUtility::forward<From>(value));
    };

    // 배열 new는 첫 원소의 주소를 반환하므로 construct_at()의 반환 타입까지 검사함
    template <typename T, typename... Args>
    concept Constructible = requires(Args&&... args)
    {
        { ::new (Placement{}, static_cast<void*>(nullptr)) T(JoyUtility::forward<Args>(args)...) } -> SameAs<T*>;
    };

    template <typename T>
    concept CopyConstructible = Constructible<T, const T&>;

    // 이동 생성자의 존재 자체를 검사하는 것이 아니라,
    // rvalue를 전달하여 T를 생성할 수 있는지 검사한
    // 따라서 복사 생성자만으로 rvalue 생성이 가능한 경우에도 true일 수 있음
    template <typename T>
    concept MoveConstructible = Constructible<T, T&&>;
    template <typename T>
    concept CopyAssignable = requires(T & destination, const T & source)
    {
        destination = source;
    };
    template <typename T>
    concept MoveAssignable = requires(T & destination, T & source)
    {
        destination = JoyUtility::move(source);
    };
    template <typename T, typename... Args>
    concept NothrowConstructible = Constructible<T, Args...> && requires(Args&&... args)
    {
        { ::new (Placement{}, static_cast<void*>(nullptr)) T(JoyUtility::forward<Args>(args)...) } noexcept;
    };

    template <typename T>
    concept NothrowCopyConstructible = NothrowConstructible<T, const T&>;

    template <typename T>
    concept NothrowCopyAssignable = requires(T& a, const T& b)
    {
        { a = b } noexcept;
    };

    template <typename T, typename... Types>
    concept OneOf = (same<T, Types> || ...);

    template <typename T>
    using remove_cvref_t = remove_cv_t<remove_reference_t<T>>;

    namespace Detail
    {
        template <typename... Types> inline constexpr bool unique_types = true;
        template <typename Head, typename... Tail>
        inline constexpr bool unique_types<Head, Tail...> = !OneOf<Head, Tail...> && unique_types<Tail...>;

        template <typename T, typename Head, typename... Tail>
        constexpr size_type type_index() noexcept
        {
            if constexpr (same<T, Head>)
            {
                return 0;
            }
            else
            {
                return 1 + type_index<T, Tail...>();
            }
        }

        template <typename T, typename... Types>
        concept UniqueElement = (size_type(0) + ... + size_type(same<T, Types>)) == 1;

        template <typename T> inline constexpr bool is_pair = false;
        template <typename T> inline constexpr bool is_tuple = false;

        template <typename P>
        concept ProductSource = is_pair<remove_cvref_t<P>> || is_tuple<remove_cvref_t<P>>;

        template <typename P> P&& product_source() noexcept;
        template <size_type I, typename P>
        using product_arg_t = decltype(product_source<P>().template get<I>());

        // 참조가 임시 객체를 전세로 얻으면 세미콜론에서 강제 퇴거당함
        template <typename T, typename Arg>
        concept ElementBindable = is_lvalue_reference<T> && is_lvalue_reference<Arg>
            && ImplicitlyConvertible<remove_reference_t<Arg>*, remove_reference_t<T>*>;

        template <typename T, typename Arg>
        concept ElementConstructible = ElementBindable<T, Arg> || (!is_lvalue_reference<T> && Constructible<T, Arg>);

        template <typename T, typename Arg>
        concept ElementNothrow = ElementBindable<T, Arg> || NothrowConstructible<T, Arg>;
    }

    template <size_type I, Detail::ProductSource P>
        requires requires(P&& source) { JoyUtility::forward<P>(source).template get<I>(); }
    constexpr decltype(auto) get(P&& source) noexcept
    {
        return JoyUtility::forward<P>(source).template get<I>();
    }
    template <typename T, Detail::ProductSource P>
        requires requires { remove_cvref_t<P>::template index_of<T>(); }
    constexpr decltype(auto) get(P&& source) noexcept
    {
        return JoyUtility::get<remove_cvref_t<P>::template index_of<T>()>(JoyUtility::forward<P>(source));
    }

    // 길이와 인덱스에 실수나 bool이 암묵적으로 들어오는 걸 막음
    template <typename T>
    concept Integer = OneOf<T, char, signed char, unsigned char, wchar_t, char8_t, char16_t, char32_t,
        short, unsigned short, int, unsigned int, long, unsigned long, long long, unsigned long long>;

    // 사용자 타입의 복사 특성은 추측하지 않고 기본형만 따로 처리함
    template <typename T>
    concept Arithmetic = Integer<T> || OneOf<T, bool, float, double, long double>;

    // 대입 도중 예외가 나면 이미 밀어낸 원소를 복구할 수 없음
    template <typename T>
    concept NothrowAssignable = requires(T& a, T& b)
    {
        { a = JoyUtility::move(b) } noexcept;
    } || NothrowCopyAssignable<T>;

    // 완전한 타입인지, 소멸자를 호출할 수 있는지,
    // 소멸 과정이 noexcept인지 검사
    // 소멸자가 예외를 던지면 예외 복구 과정에서 또 다른 예외가 발생하여
    // 가정이 파탄나고 인생이 무너지므로 컨테이너에서 허용 X
    template <typename T>
    concept NothrowDestructible = requires(T * ptr)
    {
        sizeof(T);
        { (*ptr).~T() } noexcept;
    };

    template <typename T>
    concept ProductElement = is_lvalue_reference<T> || NothrowDestructible<T>;

    // --------------------------------------------------------- 공용 계산 함수 ---------------------------------------------------------

    constexpr bool match_bytes(const char* a, const char* b, size_type count) noexcept
    {
        if (!count)
        {
            return true;
        }

        // 양 끝이 다르면 가운데까지 확인할 필요 없음
        if (a[0] != b[0] || (count > 1 && a[count - 1] != b[count - 1]))
        {
            return false;
        }
        for (size_type i = 1; i < count - 1; ++i)
        {
            if (a[i] != b[i])
            {
                return false;
            }
        }
        return true;
    }

    constexpr size_type min(size_type a, size_type b) noexcept
    {
        return a < b ? a : b;
    }
    inline void copy_bytes(char* dest, const char* src, size_type count) noexcept
    {
        // 정렬을 가정하지 않고 온전히 읽을 수 있는 구간만 묶어서 복사함
        while (count >= 8)
        {
            for (size_type i = 0; i < 8; ++i)
            {
                dest[i] = src[i];
            }
            dest += 8;
            src += 8;
            count -= 8;
        }
        for (size_type i = 0; i < count; ++i)
        {
            dest[i] = src[i];
        }
    }
    inline void move_bytes(char* dest, const char* src, size_type count) noexcept
    {
        if (!count || dest == src)
        {
            return;
        }

        const size_type d = reinterpret_cast<size_type>(dest);
        const size_type s = reinterpret_cast<size_type>(src);
        if (d > s && d - s < count)
        {
            while (count)
            {
                --count;
                dest[count] = src[count];
            }
        }
        else
        {
            copy_bytes(dest, src, count);
        }
    }

    namespace Detail
    {
        struct Factor
        {
            size_type cut;
            size_type period;
        };

        // 양쪽 사전 순서에서 최대 접미사를 찾아 반복 구간을 나눔
        template <typename Needle>
        constexpr Factor factor(Needle needle, size_type count, bool reverse) noexcept
        {
            size_type cut = 0;
            size_type start = 0;
            size_type matched = 0;
            size_type period = 1;
            while (start + matched + 1 < count)
            {
                const unsigned char a = needle(start + matched + 1);
                const unsigned char b = needle(cut + matched);
                if (a == b)
                {
                    if (++matched == period)
                    {
                        start += period;
                        matched = 0;
                    }
                }
                else if ((a < b) != reverse)
                {
                    start += matched + 1;
                    matched = 0;
                    period = start + 1 - cut;
                }
                else
                {
                    cut = ++start;
                    matched = 0;
                    period = 1;
                }
            }
            return { cut, period };
        }

        template <bool Reverse>
        constexpr size_type search(const char* data, size_type size, const char* str, size_type count) noexcept
        {
            const size_type last = size - count;
            auto position = [last](size_type i) { return Reverse ? last - i : i; };
            if (!count)
            {
                return position(0);
            }
            if (count == 1)
            {
                for (size_type i = 0; i <= last; ++i)
                {
                    if (data[position(i)] == str[0])
                    {
                        return position(i);
                    }
                }
                return static_cast<size_type>(-1);
            }

            // 짧은 패턴은 주기 계산 비용을 아끼려고 바로 비교함
            if (count <= 16)
            {
                for (size_type i = 0; i <= last; ++i)
                {
                    if (match_bytes(data + position(i), str, count))
                    {
                        return position(i);
                    }
                }
                return static_cast<size_type>(-1);
            }

            // 역방향도 인덱스만 뒤집어 같은 Two-Way 검색을 씀
            auto needle = [str, count](size_type i) { return str[Reverse ? count - 1 - i : i]; };
            auto text = [data, size](size_type i) { return data[Reverse ? size - 1 - i : i]; };
            const Factor a = factor(needle, count, false);
            const Factor b = factor(needle, count, true);
            const Factor split = a.cut >= b.cut ? a : b;
            const size_type cut = split.cut;
            size_type period = split.period;
            size_type overlap = count - period;
            for (size_type i = 0; i < cut; ++i)
            {
                if (needle(i) != needle(i + period))
                {
                    period = cut > count - cut ? cut : count - cut + 1;
                    overlap = 0;
                    break;
                }
            }

            size_type known = 0;
            size_type pos = 0;
            while (pos <= last)
            {
                size_type i = cut > known ? cut : known;
                while (i < count && needle(i) == text(pos + i))
                {
                    ++i;
                }
                if (i < count)
                {
                    pos += i - cut + 1;
                    known = 0;
                    continue;
                }

                // 한 주기만큼 옮겨도 겹치는 부분은 다시 비교할 필요 없음
                i = cut;
                while (i > known && needle(i - 1) == text(pos + i - 1))
                {
                    --i;
                }
                if (i <= known)
                {
                    return position(pos);
                }
                pos += period;
                known = overlap;
            }
            return static_cast<size_type>(-1);
        }
    }

    constexpr size_type find_bytes(const char* data, size_type size, const char* str, size_type count, size_type index) noexcept
    {
        if (index > size || count > size - index)
        {
            return static_cast<size_type>(-1);
        }
        if (!count)
        {
            return index;
        }
        const size_type found = Detail::search<false>(data + index, size - index, str, count);
        return found == static_cast<size_type>(-1) ? found : index + found;
    }

    constexpr size_type rfind_bytes(const char* data, size_type size, const char* str, size_type count, size_type index) noexcept
    {
        if (count > size)
        {
            return static_cast<size_type>(-1);
        }
        return Detail::search<true>(data, min(index, size - count) + count, str, count);
    }

    // 두 배로 늘리기 전에 한도를 검사해서 오버플로를 막음
    inline size_type growth_for(size_type current, size_type minimum, size_type limit) noexcept
    {
        // 현재 용량이 limit을 초과했다면 내부 상태가 잘못된 것
        require<InvariantViolation>(current <= limit);
        // 요구 용량이 limit을 초과했다면 요청 자체가 잘못된 것
        require<LengthError>(minimum <= limit);
        // 두 경우 모두 공개처형이 일어날 수도, 안 일어날 수도 있다 (UB)

        if (minimum <= current)
        {
            return current;
        }

        // 용량이 0이면 첫 용량은 1.
        // 두 배로 늘리면 limit을 넘는 경우에는 limit으로 제한
        // current * 2 > limit 같은 방식으로 검사하면
        // 검사에 사용한 곱셈에서 먼저 오버플로우가 발생 ㄱㄴ 경험담임
        const size_type grown = current == 0 ? 1 : current > limit / 2 ? limit : current * 2;

        // 두 배로 늘려도 요청한 용량에 부족하면 호출자의 그득그득한 욕심을 비판하며 minimum을 사용
        return grown < minimum ? minimum : grown;
    }

    // --------------------------------------------------------- 이동 및 복사 선택 ---------------------------------------------------------

    // 컨테이너가 기존 원소들을 새 메모리로 옮길 때 사용하는 이사 도우미.
    // 1. 복사가 불가능하면 어쩔 수 없이 이동한다.
    // 2. 이동을 통한 생성이 noexcept라면 이동한다.
    // 3. 이동 중 예외가 발생할 수 있고 복사가 가능하면 복사한다.
    // 3번의 경우 복사 도중 예외가 발생하더라도 기존 원소를
    // 이동된 상태로 만들어버리는 문제를 피할 수 있음!
    // 실제 생성은 하지 않고 어떤 참조 타입을 반환할지만 결정
    // decltype(auto)를 써야 각 분기의 참조 타입이 그대로 보존
    template <typename T>
    constexpr decltype(auto) move_if_noexcept(T& value) noexcept
    {
        if constexpr (!CopyConstructible<T> || requires { { T(JoyUtility::move(value)) } noexcept; })
        {
            return JoyUtility::move(value);
        }
        else
        {
            return static_cast<const T&>(value);
        }
    }
    // 위의 이사 도우미와 비슷하지만 이미 생성된 객체에 대입하는 버전
    // move_if_noexcept()와 달리 실제 대입 연산까지 수행
    // 복사를 선택하더라도 복사 대입에서 예외가 발생할 수 있으므로
    // 함수 이름에 noexcept가 들어간다고 함수 자체가 noexcept인 것은 아니라는 마술
    template <typename T>
        requires (CopyAssignable<T> || MoveAssignable<T>)
    void assign_if_noexcept(T& destination, T& source)
    {
        if constexpr (!CopyAssignable<T> || requires { { destination = JoyUtility::move(source) } noexcept; })
        {
            destination = JoyUtility::move(source);
        }
        else
        {
            destination = static_cast<const T&>(source);
        }
    }

    // 이동 생성 한 번과 이동 대입 두 번으로 두 객체의 값을 교환
    // 해당 연산들이 예외를 던지지 않을 때만 swap도 noexcept
    template <typename T>
        requires (MoveConstructible<T>&& MoveAssignable<T>)
    constexpr void swap(T& a, T& b) noexcept(noexcept(T(JoyUtility::move(a))) && noexcept(a = JoyUtility::move(b)))
    {
        // 기본형은 주소 연산자로 장난 못 치니까 상수 평가도 가능함
        if constexpr (Arithmetic<T>)
        {
            if (&a == &b)
            {
                return;
            }
        }
        // 악의적이고 비열한 사용자가 T의 operator&를 오버로드했을 수도 있음
        // 그래서 char reference로 변환한 뒤 내장 주소 연산자를 사용하여
        // 실제 객체의 주소를 비교
        // 자기 자신과 스왑하는 경우 불필요한 자기 이동을 방지
        // 이딴 짓을 왜하는거지
        else if (&reinterpret_cast<const volatile char&>(a) == &reinterpret_cast<const volatile char&>(b))
        {
            return;
        }

        T temp(JoyUtility::move(a));
        a = JoyUtility::move(b);
        b = JoyUtility::move(temp);
    }

    namespace Detail
    {
        template <typename T>
        concept MemberSwap = requires(T& a, T& b)
        {
            { a.swap(b) } noexcept;
        };

        template <typename T>
        concept ElementSwappable = MemberSwap<T> || requires(T& a, T& b)
        {
            JoyUtility::swap(a, b);
        };

        template <typename T>
        concept ElementNothrowSwap = MemberSwap<T> || requires(T& a, T& b)
        {
            { JoyUtility::swap(a, b) } noexcept;
        };

        // 벡터에 이삿짐센터 부를 뻔함. 집문서만 바꾸면 끝임
        template <ElementSwappable T>
        constexpr void swap_element(T& a, T& b) noexcept(ElementNothrowSwap<T>)
        {
            if constexpr (MemberSwap<T>)
            {
                a.swap(b);
            }
            else
            {
                JoyUtility::swap(a, b);
            }
        }
    }
}


// --------------------------------------------------------- 객체 수명 관리 ---------------------------------------------------------

namespace JoyUtility
{
    // 이미 확보된 메모리 주소에 T 객체의 수명을 시작
    // 완벽 전달을 통해 호출자가 전달한 인자의 참조 타입을 보존
    // nullptr 검사는 가능하지만, 해당 주소에 충분한 공간이 있는지,
    // 정렬이 맞는지, 기존 객체의 수명이 끝났는지는 검사 x
    // 그것까지는 호출자가 알아서 책임 ㄱㄱ 호출자도 스스로 인생에 대해 책임지는 법을 배워야함
    template <typename T, typename... Args>
        requires (unqualified<T>&& Constructible<T, Args...>)
    T* construct_at(T* ptr, Args&&... args)
    {
        require<NullPointer>(ptr != nullptr);

        return ::new (Placement{}, static_cast<void*>(ptr)) T(JoyUtility::forward<Args>(args)...);
    }

    // 메모리를 해제하지 않고 객체의 수명만 종료
    // 생성과 메모리 할당을 분리했으므로 소멸과 메모리 해제도 분리
    // const 객체의 소멸자를 호출하는 것이 가능하므로 construct_at이랑 동일한 제약은 필요 없어보임
    template <NothrowDestructible T>
    void destroy_at(T* ptr) noexcept
    {
        require<NullPointer>(ptr != nullptr);
        (*ptr).~T();
    }

    // 연속된 여러 객체를 역순으로 소멸
    // count가 0이면 아무 객체도 접근하지 않으므로 nullptr도 허용
    template <NothrowDestructible T>
    void destroy_n(T* ptr, size_type count) noexcept
    {
        // 함정 카드 발동! count가 0이면 또 범죄가 아닐 수 있음!
        require<NullPointer>(ptr != nullptr || count == 0);

        while (count)
        {
            ptr[--count].~T();
        }
    }
}

#endif
