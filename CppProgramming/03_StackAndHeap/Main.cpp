#include <iostream>
#include <vector>
#include <chrono>

struct Bullet {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 1.0f;
};

int main() {
    constexpr int COUNT = 1'000'000;

    auto start1 = std::chrono::steady_clock::now();
    {
        std::vector<Bullet*> ptr_bullets;
        ptr_bullets.reserve(COUNT);
        for (int i = 0; i < COUNT; ++i) {
            ptr_bullets.push_back(new Bullet());
        }
        for (int i = 0; i < COUNT; ++i) {
            delete ptr_bullets[i];
        }
    }
    auto end1 = std::chrono::steady_clock::now();
    auto duration1 = std::chrono::duration_cast<std::chrono::microseconds>(end1 - start1).count();

    auto start2 = std::chrono::steady_clock::now();
    {
        std::vector<Bullet> bullets(COUNT);
        bullets[COUNT - 1].x = 1.0f;
    }
    auto end2 = std::chrono::steady_clock::now();
    auto duration2 = std::chrono::duration_cast<std::chrono::microseconds>(end2 - start2).count();

    std::cout << "1. new/delete: " << duration1 << " us\n";
    std::cout << "2. vector:   " << duration2 << " us\n";

    return 0;
}
