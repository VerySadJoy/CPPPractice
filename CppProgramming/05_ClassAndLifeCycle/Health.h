#pragma once
#include <iostream>

class Health
{
public:
	explicit Health(int maxHP) : hp(maxHP), maxHP(maxHP)
	{
        if (maxHP <= 0)
        {
            die();
        }
	}
	~Health() = default;
	int GetHP() const
	{
		return hp;
	}
	void SetHP(int hp)
	{
		this->hp = (hp >= 0) ? hp : 0;
		std::cout << this->hp << " / " << maxHP << "\n";
	}
    // 꿈을 포기하고 죽어줘.
    // C++을 하려면 UB를 의도적으로 일으키는 경험은 반드시 필요
    [[noreturn]] inline void die() noexcept
    {
        // 컴파일러 종속적이라 취소
        // 매크로도 쓰기 싫음
        // __builtin_trap();
        void (* volatile badBoy)() = nullptr;

        badBoy();

        const char* badString = "Fuck!";

        volatile char* p = const_cast<char*>(badString);
        p[0] = 'H';

        // 이 모든 것은 컴파일러의 뜻대로이니, 컴파일러시여 부디 저의 volatile을 굽어살피소서.
        // — 개발자 일동
        // 계약을 위반한 이들에게 죽음을...
        // 죄형법정주의를 지원하소서
        volatile int doNotOptimizeThisLoopPleaseCompiler = 0;

        // 두 번의 사형을 피했으면 무기징역
        while (true)
        {
            (void)doNotOptimizeThisLoopPleaseCompiler;
        }
    }
private:
	int hp = 0;
	int maxHP = 0;
};