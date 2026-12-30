#include <cstring>
#include <iostream>

int GetStringLength(const char* string)
{
	int count = 0;
	int index = 0;
	while (true)
	{
		if (string[index] == '\0')
		{
			return count;
		}

		++count;
		++index;
	}
}

class SimpleString
{
public:
	SimpleString(const char* value)
	{
		size_t length = strlen(value) + 1;
		data = new char[length] {};
		strcpy_s(data, length, value);
	}
	~SimpleString()
	{
		if (data)
		{
			delete[] data;
			data = nullptr;
		}
	}
private:
	char* data = nullptr;
};

//int main()
//{
// //   // 리터럴은 읽기 전용 메모리. char*로 받으면 컴파일 오류
// //   const char* literal = "Joy";
//
// //   // 배열에 복사본을 만든다. 수정 가능
// //   char name[] = "Joy";
//	//char nameArray[] = "Joy";
//
//	//name[0] = 'B';
//	//int test = GetStringLength(literal);
//	//char* nameData = nullptr;
//	//size_t length = strlen(name);
//
//	//nameData = new char[length + 1] {};
//	//memset(nameData, 0, length + 1);
//	//
//	//delete nameData;
//
//	//std::cout << sizeof(name) << '\n';        // 7 : '\0' 포함 배열 크기
// //   std::cout << test << '\n';        // 7 : '\0' 포함 배열 크기
// //   std::cout << length << '\n';        // 7 : '\0' 포함 배열 크기
// //   std::cout << std::strlen(name) << '\n';   // 6 : '\0' 앞까지의 길이
// //   std::cout << literal << ", " << name << '\n';
//	// B
//	char name[5];
//	std::memcpy(name, "Sword", 5);
//	std::cout << name << '\n';
//}

#include <charconv>
#include <iostream>
#include <string>
#include <string_view>

int Split(std::string_view line, std::string_view* words, int maxCount)
{
    // 함수 시그니처를 유지하고 새 함수 추가를 못하는 이상 maxCount가 실제 배열보다 큰 경우를 방어할 적절한 방법을 찾지 못했다.
    // 아니 나는 이에 대한 경이로운 증명을 찾았으나, 여백이 좁아 적지 않는다.
    if (words == nullptr || maxCount <= 0)
    {
        return 0;
    }

    int count = 0;
    std::size_t pos = 0;

    while (pos < line.size() && count < maxCount)
    {
        pos = line.find_first_not_of(" \t", pos);

        if (pos == std::string_view::npos)
        {
            break;
        }

        std::size_t spacePos = line.find_first_of(" \t", pos);

        if (spacePos == std::string_view::npos)
        {
            words[count++] = line.substr(pos);
            break;
        }

        words[count++] = line.substr(pos, spacePos - pos);
        pos = spacePos + 1;
    }

    return count;
}

void Execute(std::string_view line)
{
    constexpr int MAX_WORDS = 10; // 명세 ㅈ까
    constexpr int MAX_SPAWN_COUNT = 100; // 명세 ㅈ까
    constexpr std::size_t MAX_LINE_LENGTH = 4096; // 명세 ㅈ까
    constexpr std::size_t MAX_NAME_LENGTH = 64; // 명세 ㅈ까

    if (line.size() > MAX_LINE_LENGTH)
    {
        std::cout << "알 수 없는 명령: [입력 생략]\n";
        return;
    }

    for (unsigned char ch : line)
    {
        if ((ch < 0x20 && ch != '\t') || ch == 0x7F)
        {
            std::cout << "알 수 없는 명령: [입력 생략]\n";
            return;
        }
    }

    std::string_view words[MAX_WORDS];
    int count = Split(line, words, MAX_WORDS);

    if (count == 0)
    {
        std::cout << "알 수 없는 명령: " << line << '\n';
        return;
    }

    if (words[0] == "spawn" && count == 3)
    {
        if (words[1].size() > MAX_NAME_LENGTH)
        {
            std::cout << "알 수 없는 명령: " << line << '\n';
            return;
        }

        int spawnCount = 0;
        std::string_view numStr = words[2];

        auto [ptr, ec] = std::from_chars(
            numStr.data(),
            numStr.data() + numStr.size(),
            spawnCount
        );

        if (ec != std::errc() ||
            ptr != numStr.data() + numStr.size() ||
            spawnCount <= 0 ||
            spawnCount > MAX_SPAWN_COUNT)
        {
            std::cout << "잘못된 개수입니다 (1~"
                << MAX_SPAWN_COUNT << "): "
                << numStr << '\n';
            return;
        }

        for (int i = 0; i < spawnCount; ++i)
        {
            std::cout << words[1] << " 생성\n";
        }
    }
    else if (words[0] == "say" && count >= 2)
    {
        std::size_t msgStart = words[1].data() - line.data();
        std::size_t msgEnd = line.find_last_not_of(" \t");

        std::cout << "[채팅] "
            << line.substr(msgStart, msgEnd - msgStart + 1)
            << '\n';
    }
    else
    {
        std::cout << "알 수 없는 명령: " << line << '\n';
    }
}
// 1. 원본 문자열의 메모리가 유효하고 무효화되지 않는 동안까지 사용. 현재 구현에서는 Execute()가 실행되는 동안에만 사용하므로 문제가 없을 것으로 사료됨.
// 2. 도움말의 std::stoi를 그대로 사용했다면 std::invalid_argument 예외가 발생. 현재 구현에서는 CPP의 신처럼 개쩔게 구현해둠.

#include <climits>
#include <cstddef>
#include <limits>
#include <string_view>

int CountCharacters(std::string_view text) noexcept
{
    // 막지 못한 것들. 해결법을 못찾음 ㅠ
    // 1. Dangling string_view
    // 2. DoS
    // 3. INT_MAX를 초과하는 문자 개수
    // 4. AK-47을 꺼내고 함수를 리팩토링하라고 협박하는 강도
    static_assert(CHAR_BIT == 8, "UTF-8 requires 8-bit bytes");

    constexpr int maxCount = std::numeric_limits<int>::max();

    int count = 0;
    std::size_t i = 0;

    while (i < text.size())
    {
        const auto lead = static_cast<unsigned char>(text[i]);

        std::size_t width = 1;
        unsigned char lower = 0x80;
        unsigned char upper = 0xBF;

        if (lead <= 0x7F)
        {
            // ASCII
        }
        else if (lead >= 0xC2 && lead <= 0xDF)
        {
            width = 2;
        }
        else if (lead >= 0xE0 && lead <= 0xEF)
        {
            width = 3;

            if (lead == 0xE0)
            {
                lower = 0xA0;
            }
            if (lead == 0xED)
            {
                upper = 0x9F;
            }
        }
        else if (lead >= 0xF0 && lead <= 0xF4)
        {
            width = 4;

            if (lead == 0xF0)
            {
                lower = 0x90;
            }
            if (lead == 0xF4)
            {
                upper = 0x8F;
            }
        }
        else
        {
            return -1;
        }

        if (text.size() - i < width)
        {
            return -1;
        }

        for (std::size_t j = 1; j < width; ++j)
        {
            const auto ch = static_cast<unsigned char>(text[i + j]);

            if (ch < lower || ch > upper)
            {
                return -1;
            }

            lower = 0x80;
            upper = 0xBF;
        }

        if (count == maxCount)
        {
            return -1;
        }

        ++count;
        i += width;
    }

    return count;
}