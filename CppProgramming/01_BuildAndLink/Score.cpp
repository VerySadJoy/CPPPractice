// Score.cpp
#include "Score.h"

void AddScore(int amount)
{
    totalScore = Clamp(totalScore + amount, 0, 999);
}

int GetScore()
{
    return totalScore;
}