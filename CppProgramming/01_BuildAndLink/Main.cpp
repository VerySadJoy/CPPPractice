// Main.cpp
#include "Score.h"
#include <iostream>

int main()
{
    AddScore(700);
    AddScore(500);
    std::cout << GetScore() << '\n';   // 999
}