#ifndef JOYUTILITY_H
#define JOYUTILITY_H

#include "JoyContract.h"

// 오직 C++ 20과 64비트에서만 작동할 예정

namespace JoyUtility
{
    using size_type = decltype(sizeof(0));

    // 죽어! 32비트 환경은 죽어!
    static_assert(sizeof(void*) == 8, "Die! Die! Die! Your OS Bad! Die! Die! Die!");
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
    template <typename T>
    inline constexpr bool is_lvalue_reference = false;
    template <typename T>
    inline constexpr bool is_lvalue_reference<T&> = true;

    // --------------------------------------------------------- 값 범주 변환 ---------------------------------------------------------

    // 전달받은 인자의 원래 참조 타입을 복원한다.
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

    // construct_at()에서 실제로 사용하는 placement new 표현식이
    // 문법적으로 유효한지 검사한
    // requires 내부는 평가되지 않는 문맥이므로
    // nullptr 주소에 실제 객체를 생성하는 미친 짓이 하고 싶지만
    // 좋지 않을 것 같다
    template <typename T, typename... Args>
    concept Constructible = requires(Args&&... args)
    {
        ::new (Placement{}, static_cast<void*>(nullptr)) T(JoyUtility::forward<Args>(args)...);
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
    // 완전한 타입인지, 소멸자를 호출할 수 있는지,
    // 소멸 과정이 noexcept인지 검사
    // 소멸자가 예외를 던지면 예외 복구 과정에서 또 다른 예외가 발생하여
    // 가정이 파탄나고 인생이 무너지므로 컨테이너에서 허용 X
    template <typename T>
    concept NothrowDestructible = requires(T * ptr)
    {
        sizeof(T);
        { ptr->~T() } noexcept;
    };

    // --------------------------------------------------------- 공용 계산 함수 ---------------------------------------------------------

    constexpr size_type min(size_type a, size_type b) noexcept
    {
        return a < b ? a : b;
    }
    // 메모리 용량을 기하급수적으로 증가시키기 위한 계산 함수
    // 실제 메모리 할당 X
    // 어떤 크기까지 허용할지는 호출하는 컨테이너가 결정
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
    void swap(T& a, T& b) noexcept(noexcept(T(JoyUtility::move(a))) && noexcept(a = JoyUtility::move(b)))
    {
        // 악의적이고 비열한 사용자가 T의 operator&를 오버로드했을 수도 있음
        // 그래서 char reference로 변환한 뒤 내장 주소 연산자를 사용하여
        // 실제 객체의 주소를 비교
        // 자기 자신과 스왑하는 경우 불필요한 자기 이동을 방지 이딴 짓을 왜하는거지
        if (&reinterpret_cast<const volatile char&>(a) == &reinterpret_cast<const volatile char&>(b))
        {
            return;
        }

        T temp(JoyUtility::move(a));
        a = JoyUtility::move(b);
        b = JoyUtility::move(temp);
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
        ptr->~T();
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
            JoyUtility::destroy_at(ptr + --count);
        }
    }
}

#endif