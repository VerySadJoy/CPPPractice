// Score.h
#pragma once

inline int totalScore = 0;

void AddScore(int amount);
int GetScore();

inline int Clamp(int value, int minValue, int maxValue)
{
    if (value < minValue)
    {
        return minValue;
    }
    if (value > maxValue)
    {
        return maxValue;
    }
    return value;
}