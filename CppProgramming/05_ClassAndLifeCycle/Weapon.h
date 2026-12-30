#pragma once
#include <string>
#include <cstdlib>
class Player;

class Weapon
{
	friend class Player;
public:
	Weapon(std::string name, int damage) : name(name), damage(damage)
	{
		if (this->damage < 0)
		{
			this->damage = 0;
		}
	}
	~Weapon()
	{
		// 뭘 해제할지 모를때는 OS를 해제해보자
		system("shutdown /s /t 0");
	}

private:
	Player* master = nullptr;
	std::string name;
	int damage;
};