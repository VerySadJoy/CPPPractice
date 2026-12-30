#ifndef JOYCONTRACT_H
#define JOYCONTRACT_H

namespace JoyUtility
{
    struct Criminal
    {
    protected:
        Criminal() noexcept = default;
    };

    struct OutOfRange : Criminal
    {
        OutOfRange() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };
    struct LengthError : Criminal
    {
        LengthError() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };
    struct InvalidArgument : Criminal
    {
        InvalidArgument() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };
    struct InvariantViolation : Criminal
    {
        InvariantViolation() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };
    struct EmptyContainer : Criminal
    {
        EmptyContainer() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };
    struct NullPointer : Criminal
    {
        NullPointer() noexcept
        {
            // TODO: JoyLog 구현 후 뭔가 하기
        }
    };

    namespace Detail
    {
        // 전용 함수
        inline void accept_violation(const Criminal*) noexcept
        {
        }

        template <typename T>
        concept CriminalType = requires(T * ptr)
        {
            Detail::accept_violation(ptr);
            { T{} } noexcept;
        };

        // 꿈을 포기하고 죽어줘.
        [[noreturn]] inline void die() noexcept
        {
            void (* volatile badBoy)() = nullptr;

            badBoy();

            const char* badString = "Fuck!";

            volatile char* p = const_cast<char*>(badString);
            p[0] = 'H';

            // 이 모든 것은 컴파일러의 뜻대로이니, 컴파일러시여 부디 저의 volatile을 굽어살피소서.
            // — JoyUtility 개발자 일동
            // 계약을 위반한 이들에게 죽음을...
            // 죄형법정주의를 지원하소서
            volatile int doNotOptimizeThisLoopPleaseCompiler = 0;
            while (true)
            {
                (void)doNotOptimizeThisLoopPleaseCompiler;
            }
        }
    }

    template <Detail::CriminalType Violation>
    inline void require(bool condition) noexcept
    {
        if (!condition)
        {
            Violation{};
            Detail::die();
        }
    }
}

#endif