#include <iostream>

void AddTenByValue(int value)
{
	value += 10;
}

void AddTenByReference(int& value)
{
	value += 10;
}

void AddTenByPtr(int* const value)
{
	if (!value)
	{
		return;
	}
	*value += 10;
}

int main()
{
	int health = 10;

	AddTenByValue(health);
	std::cout << health << "\n";
	health = 10;

	AddTenByReference(health);
	std::cout << health << "\n";

	health = 10;
	AddTenByPtr(&health);
	std::cout << health << "\n";

	return 0;
}