#pragma once

#include <string>

// 이름, 레벨, 최대 레벨 값을 가지는 클래스.
class Player
{
public:
	// 생성자
	Player(const char* name, int level);
	// 소멸
	~Player();
	// 복사
	Player(const Player& other);
	// 대입
	Player& operator=(const Player& other);
	// 이동
	Player(Player&& other);
	// 대입2
	Player& operator=(Player&& other);

	// 정보 출력 함수.
	void Print();

private:
	const char* name;
	int level = 1;
	const int maxLevel = 100;
};