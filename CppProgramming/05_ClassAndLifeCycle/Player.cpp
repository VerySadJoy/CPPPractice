#include "Player.h"
#include <iostream>

Player::Player(const char* name, int level) : name(name), level(level)
{
	this->name = new char[strlen(name) + 1];
	this->name = const_cast<char*>(name);
	std::cout << name << " Init\n";
}

Player::~Player()
{
	if (name)
	{
		delete[] name;
	}
	std::cout << name << " Die\n";
}

Player::Player(const Player& other) : name(other.name), level(other.level)
{
	std::cout << name << " Copy\n";
}

Player& Player::operator=(const Player& other)
{
	std::cout << name << " Assign\n";
	this->name = name;
	this->level = level;

	return *this;
}

void Player::Print()
{
	std::cout << "이름: " << name << " | 레벨: " << level << "\n";
}