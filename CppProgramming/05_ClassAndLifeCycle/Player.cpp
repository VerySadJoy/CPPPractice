#include "Player.h"
#include <iostream>

Player::Player(std::string name, int hp) : name(name), health(hp), weapon(nullptr)
{
}

Player::~Player()
{
    if (weapon)
    {
        weapon->master = nullptr;
    }
}

void Player::Attack(Player& player) const
{
	if (!weapon)
	{
		std::cout << name << " has no weapon\n";
		return;
	}
	std::cout << name << " uses " << weapon->name << " Attack\n" << player.name << " HP ";
	player.health.SetHP(player.health.GetHP() - weapon->damage);
}

void Player::Equip(Weapon& weapon)
{
    if (this->weapon == &weapon)
    {
        return;
    }
    if (this->weapon)
    {
        this->weapon->master = nullptr;
    }
    if (weapon.master)
    {
        weapon.master->weapon = nullptr;
    }

    this->weapon = &weapon;
    weapon.master = this;
}