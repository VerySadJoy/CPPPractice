#pragma once

#include "Weapon.h"
#include "Health.h"
#include <string>

// 이름, 레벨, 최대 레벨 값을 가지는 클래스.
class Player
{
public:
	// 생성자
	Player(std::string name, int hp);
	// 소멸
	~Player();

	// Attack
	void Attack(Player& player) const;

	void Equip(Weapon& weapon);

public:
	Health health;
private:
	std::string name;
	Weapon* weapon;
};