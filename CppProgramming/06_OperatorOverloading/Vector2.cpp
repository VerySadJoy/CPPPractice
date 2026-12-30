#include "Vector2.h"
#include <ostream>
Vector2::Vector2(float x, float y)
	: x(x), y(y)
{
}

Vector2 Vector2::operator+(const Vector2& other)
{
	return Vector2(x + other.x, y + other.y);
}
// Vector2를 std::cout << 에서 출력 가능하도록 연산자 오버로딩.
std::ostream& operator<<(std::ostream& os, const Vector2& vector)
{
	os << "(" << vector.x << ", " << vector.y << ")";
	return os;
}