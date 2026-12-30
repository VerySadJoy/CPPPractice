#include <iostream>
#include "Vector2.h"
int main()
{
    Vector2 a{ 1.0f, 2.0f };
    Vector2 b{ 3.0f, 4.0f };

    std::cout << a + b << ' ' << 2.0f * a << ' ' << (a == b) << '\n';
}