#include <iostream>
#include <string>

struct Monster
{
    std::string name;
    int hp;
    int x;
};

// 몬스터의 상태를 출력한다.
void PrintMonster(const Monster& monster)
{
    std::cout << monster.name << " " << monster.hp << " " << monster.x << "\n";
}

// 체력을 줄인다. 0보다 작아지면 0으로 만든다.
void ApplyDamage(Monster& monster, int damage) // 데미지가 음수인 경우 회복하겠지만 조건에 그걸 막으란 말은 없길래 냅둠
{
    monster.hp = (monster.hp < damage) ? 0 : monster.hp - damage;
}

// 살아 있는 몬스터 중 x에서 가장 가까운 몬스터의 주소를 반환한다.
// 살아 있는 몬스터가 없으면 nullptr을 반환한다.
Monster* FindNearest(Monster* monsters, int count, int x)
{
    if (monsters == nullptr || count <= 0) // main 코드 상 monsters랑 count랑이 별개 변수길래 monsters는 nullptr인데 count > 0인 경우 방어
    {
        return nullptr;
    }

    Monster* min = nullptr;
    unsigned int minD = 0;

    for (int i = 0; i < count; ++i)
    {
        if ((monsters + i)->hp <= 0) // 예제 코드가 포인터 연산이 나오길래 나도 포인터 연산으로 함. 인덱스 말고
        {
            continue;
        }
        unsigned int distance = ((monsters + i)->x > x) ? ((monsters + i)->x - x) : (x - (monsters + i)->x); // 오버플로우 가정 X
        if (min == nullptr || distance < minD)
        {
            minD = distance;
            min = (monsters + i);
        }
    }
    return min;
}

void Reverse(int* begin, int* end)
{
    end--;
    while (begin < end)
    {
        int temp = *begin;
        *begin = *end;
        *end = temp;

        ++begin;
        --end;
    }
}



int main()
{
    int values[5] = { 1, 2, 3, 4, 5 };
    Reverse(values, values + 5);   // 5 4 3 2 1
}