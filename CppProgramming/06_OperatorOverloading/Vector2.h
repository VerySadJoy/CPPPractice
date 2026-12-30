#include <iostream>

struct Vector2
{
    float x = 0.0f;
    float y = 0.0f;

    // 복합 대입은 멤버로: 왼쪽 객체를 바꾸고 자신을 반환
    Vector2& operator+=(const Vector2& other)
    {
        x += other.x;
        y += other.y;
        return *this;
    }

    // ==는 C++20에서 컴파일러가 멤버별 비교로 만들어 준다
    bool operator==(const Vector2&) const = default;
};

// 이항 산술은 비멤버로: += 를 재사용, 양쪽 피연산자를 대칭으로 다룬다
Vector2 operator+(Vector2 left, const Vector2& right)
{
    left += right;
    return left;
}

// 왼쪽이 Vector2가 아니므로 반드시 비멤버
Vector2 operator*(float scalar, const Vector2& v)
{
    return { scalar * v.x, scalar * v.y };
}

// 왼쪽이 std::ostream이므로 비멤버. private 멤버가 필요하면 friend로 선언
std::ostream& operator<<(std::ostream& os, const Vector2& v)
{
    return os << '(' << v.x << ", " << v.y << ')';
}