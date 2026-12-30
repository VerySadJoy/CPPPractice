// Main.cpp
#include "Player.h"
#include "Weapon.h"

int main()
{
    Weapon sword("Sword", 70);
    Player knight("Knight", 100);
    Player rogue("Rogue", 80);

    rogue.Attack(knight);
    knight.Equip(sword);
    knight.Attack(rogue);
    knight.Attack(rogue);
}
// 불쌍한 rogue 일방 폭행을 당했어
// 1. 아 전 반대로 전방 선언했는데요 ㅠ 다음에는 그냥 둘 다 해도 될 것 같습니다.
// 2. 만약 sword가 먼저 소멸했다면 weapon은 이미 수명이 끝난 객체를 가리키게 되고,
// weapon->master에 접근하는 순간 UB 발생 근데 지금 main에서는 별로 안중요해 보이는디 숨겨진 답이 있나봄