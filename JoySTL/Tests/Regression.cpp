#include "../JoySTL/JoyOptional.h"
#include "../JoySTL/JoyPair.h"
#include "../JoySTL/JoySpan.h"
#include "../JoySTL/JoyStringView.h"
#include "../JoySTL/JoyVector.h"

using size_type = JoyUtility::size_type;

template <typename T>
concept HasThird = requires(T& pair)
{
    pair.template get<2>();
};

static_assert(!HasThird<JoyPair<int, int>>);
static_assert(sizeof(JoyPair<int, int>) == 8);
static_assert(!JoyUtility::Constructible<JoyPair<const int&, int>, int, int>);
static_assert(!JoyUtility::Constructible<JoyPair<const int&, int>, short&, int>);
static_assert(!JoyUtility::Constructible<JoyPair<int&, int>>);
static_assert(!JoyUtility::CopyAssignable<JoyPair<const int, int>>);
static_assert(JoyUtility::SameAs<decltype(JoyPair(1, 2).get<0>()), int&&>);

constexpr bool test_pair()
{
    JoyPair<int, int> a;
    auto b = JoyUtility::make_pair(3, 4);
    if (a.first || a.second || !(a < b) || !(b > a) || b == a)
    {
        return false;
    }
    a.swap(b);
    auto& [x, y] = a;
    JoyUtility::get<1>(a) = 7;
    int i = 0;
    int j = 0;
    auto refs = JoyUtility::tie(i, j);
    refs = a;
    refs.get<0>() = 5;
    JoyPair<long, long> wide = a;
    return x == 3 && y == 7 && i == 5 && j == 7 && b == JoyPair(0, 0) && wide >= a && wide <= a;
}

static_assert(test_pair());

struct MoveOnly
{
    int value;

    explicit MoveOnly(int n) noexcept : value(n) {}
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&&) noexcept = default;
    MoveOnly& operator=(MoveOnly&&) noexcept = default;
};

using Owned = JoyPair<JoyString, int>;
using Borrowed = JoyPair<JoyStringView, int>;
static_assert(JoyUtility::Constructible<Borrowed, Owned&>);
static_assert(!JoyUtility::Constructible<Borrowed, Owned&&>);
static_assert(!JoyUtility::Constructible<Borrowed, const Owned&&>);
static_assert(!JoyUtility::CopyConstructible<JoyPair<MoveOnly, int>>);
static_assert(JoyUtility::NothrowConstructible<JoyPair<MoveOnly, int>, int, int>);
static_assert(!JoyUtility::ImplicitlyConvertible<JoyPair<int, int>, JoyPair<MoveOnly, int>>);

struct Strike
{
    static inline bool fail = false;
    int value;

    explicit Strike(int n) noexcept : value(n) {}
    Strike(const Strike& other) : value(other.value)
    {
        if (fail)
        {
            throw 1;
        }
    }
    Strike& operator=(const Strike&) = default;
    Strike(Strike&&) noexcept = default;
    Strike& operator=(Strike&&) noexcept = default;
};

bool test_pair_runtime()
{
    JoyVector<JoyPair<MoveOnly, int>> values;
    values.emplace_back(5, 1);
    values.emplace_back(7, 2);
    if (values[0].first.value != 5 || values[1].second != 2)
    {
        return false;
    }

    int a = 1, b = 2, c = 3, d = 4;
    auto left = JoyUtility::tie(a, b);
    auto right = JoyUtility::tie(c, d);
    JoyUtility::swap(left, right);
    if (a != 3 || b != 4 || c != 1 || d != 2)
    {
        return false;
    }
    left = right;
    left.first = 9;
    if (a != 9 || b != 2 || c != 1)
    {
        return false;
    }

    JoyPair<int&, MoveOnly> mixed(a, 1);
    mixed = JoyPair<int&, MoveOnly>(c, 7);
    if (&mixed.first != &a || a != c || mixed.second.value != 7)
    {
        return false;
    }

    Owned source("Joy", 3);
    Borrowed view(source);
    if (view.first.data() != source.first.data() || view.second != 3)
    {
        return false;
    }

    JoyPair<JoyString, Strike> old("old", 1);
    JoyPair<JoyString, Strike> fresh("a string too long for the inline buffer", 2);
    Strike::fail = true;
    try
    {
        old = fresh;
        return false;
    }
    catch (int error)
    {
        Strike::fail = false;
        if (error != 1 || old.first != "old" || old.second.value != 1)
        {
            return false;
        }
    }
    old = fresh;
    return old.first == fresh.first && old.second.value == 2;
}

struct Base {};
struct Derived : Base { int extra; };

static_assert(!JoyUtility::Constructible<JoySpan<Base>, Derived*, int>);
static_assert(!JoyUtility::Constructible<JoySpan<int>, const int*, int>);
static_assert(!JoyUtility::Constructible<JoySpan<int>, int*, double>);
static_assert(!JoyUtility::Constructible<JoySpan<int, 3>, int(&)[2]>);
static_assert(!JoyUtility::Constructible<JoySpan<int, 3>, JoySpan<int, 2>>);
static_assert(!JoyUtility::Constructible<JoySpan<const int>, JoyVector<int>&&>);
static_assert(!JoyUtility::Constructible<JoySpan<const int>, const JoyVector<int>&&>);
static_assert(!JoyUtility::Constructible<JoySpan<const int>, const int(&&)[2]>);
static_assert(!JoyUtility::Constructible<JoySpan<int>, JoySpan<const int>>);
static_assert(!JoyUtility::Constructible<JoySpan<const char>, JoyString&&>);
static_assert(!JoyUtility::Constructible<JoySpan<int>, const JoyVector<int>&>);
static_assert(!JoyUtility::Constructible<JoySpan<int, 1>>);

constexpr bool test_span()
{
    int array[] = { 1, 2, 3, 4 };
    JoySpan all(array);
    static_assert(decltype(all)::extent == 4);
    auto tail = all.subspan<1>();
    static_assert(decltype(tail)::extent == 3);
    tail.first<2>().back() = 7;
    JoySpan<const int> view = all;
    JoySpan<const int, 4> fixed(view);
    view.remove_prefix(1);
    view.remove_suffix(1);
    JoySpan<const int> empty;
    empty.swap(view);
    return view.empty() && view.begin() == view.end() && empty.size_bytes() == 2 * sizeof(int)
        && empty.front() == 2 && empty.back() == 7 && fixed.last<2>()[0] == 7
        && all.subspan(4).data() == all.end() && all.first(0).empty() && all.last(1).at(0) == 4
        && all.subspan(1, 2).data() == array + 1 && all.subspan<4, 0>().empty();
}

static_assert(test_span());

bool test_span_sources()
{
    JoyVector<int> values(3, 1);
    JoySpan view(values);
    for (int& value : view)
    {
        value += 2;
    }
    const JoyVector<int>& source = values;
    JoySpan read(source);
    static_assert(JoyUtility::SameAs<decltype(read), JoySpan<const int>>);
    JoySpan<int, 3> fixed(values.data(), values.size());
    JoySpan<int> empty(nullptr, 0);
    int array[] = { 1, 2, 3 };
    JoySpan partial(array, 2);
    JoyString str("abc");
    JoySpan chars(str);
    chars[1] = 'x';
    JoyStringView text(str);
    JoySpan letters(text);
    return read.size() == 3 && read[2] == 3 && fixed.data() == values.data()
        && empty.data() == nullptr && partial.size() == 2 && partial.back() == 2
        && str == "axc" && letters.size() == 3 && letters[1] == 'x';
}

template <typename T>
concept CanConstructAt = requires(T* ptr)
{
    { JoyUtility::construct_at(ptr) } -> JoyUtility::SameAs<T*>;
};

static_assert(CanConstructAt<int> && CanConstructAt<int*>);
static_assert(CanConstructAt<int(*)[3]>);
static_assert(!CanConstructAt<int[3]>);
static_assert(!JoyUtility::Constructible<int[3]>);
static_assert(!JoyUtility::Constructible<int[3][4]>);
static_assert(!JoyUtility::Constructible<int[]>);
static_assert(!JoyUtility::Constructible<void>);
static_assert(!JoyUtility::Constructible<int&>);
static_assert(!JoyUtility::NothrowConstructible<int[3]>);
static_assert(JoyUtility::NothrowCopyConstructible<int>);

struct alignas(64) Aligned
{
    const int value[16];

    explicit Aligned(int n) noexcept : value{ n }
    {
    }
};

static_assert(sizeof(JoyString) == 32);
static_assert(sizeof(JoyVector<int>) == 24);
static_assert(sizeof(JoyVector<Aligned>) == 32);
static_assert(JoyStringView("xababababababababab").find("ababababababababab") == 1);
static_assert(JoyStringView("abababababababababab").rfind("ababababababababab") == 2);
static_assert(JoyStringView().rfind("") == 0);

struct Item
{
    static inline int alive = 0;
    static inline int fail = 0;
    int value;

    explicit Item(int n) : value(n)
    {
        ++alive;
    }
    Item(const Item& other) : value(other.value)
    {
        if (fail && !--fail)
        {
            throw 1;
        }
        ++alive;
    }
    Item& operator=(const Item&)
    {
        throw 2;
    }
    ~Item() noexcept
    {
        --alive;
    }
};

bool test_vector()
{
    JoyVector<int> a;
    a.reserve(32);
    int* address = a.data();
    JoyVector<int> b(8, 7);
    a = b;
    if (a.data() != address || a.size() != 8 || a.back() != 7)
    {
        return false;
    }
    b.resize(2);
    a = b;
    a.push_back(a[0]);
    if (a.data() != address || a.size() != 3 || a.back() != 7)
    {
        return false;
    }

    JoyVector<Aligned> aligned;
    aligned.reserve(8);
    aligned.emplace_back(5);
    aligned.emplace(0, 3);
    aligned.erase(1);
    JoyVector<Aligned> moved(JoyUtility::move(aligned));
    moved.swap(aligned);
    if (!moved.empty() || aligned[0].value[0] != 3 || reinterpret_cast<size_type>(aligned.data()) % 64)
    {
        return false;
    }

    JoyVector<Item> dest;
    dest.reserve(8);
    dest.emplace_back(42);
    JoyVector<Item> source(3, Item(5));
    // 중간에 복사가 실패해도 기존 값과 살아 있는 객체 수는 유지돼야 함
    Item::fail = 2;
    try
    {
        dest = source;
        return false;
    }
    catch (int error)
    {
        return error == 1 && dest.size() == 1 && dest[0].value == 42 && Item::alive == 4;
    }
}

bool test_string()
{
    JoyString a(23, 'a');
    a.push_back('b');
    JoyString b(JoyUtility::move(a));
    if (!a.empty() || b.size() != 24 || b.back() != 'b')
    {
        return false;
    }
    b.pop_back();
    b.shrink_to_fit();
    if (b.capacity() != 23 || b != JoyString(23, 'a'))
    {
        return false;
    }
    a = b + b;
    a.swap(b);
    b.insert(1, b.data() + 2, 25);
    if (a.size() != 23 || b != JoyString(71, 'a'))
    {
        return false;
    }
    JoyString binary("a\0b", 3);
    if (("x" + binary + 'y') != JoyString("xa\0by", 5))
    {
        return false;
    }
    char data[] = "abcdef";
    JoyStringView view(data, 6);
    view.copy_runtime(data + 1, 5);
    if (view != "aabcde")
    {
        return false;
    }
    view.copy_runtime(data, 5, 1);
    return view == "abcdee";
}

unsigned random_number()
{
    static unsigned state = 37;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

bool test_search()
{
    char data[256];
    char needle[96];
    for (unsigned test = 0; test < 100000; ++test)
    {
        const size_type size = random_number() % 257;
        const size_type count = random_number() % 97;
        const size_type index = test % 4 ? random_number() % 260 : JoyStringView::npos;
        const unsigned alphabet = 1u << (test % 9);
        for (size_type i = 0; i < size; ++i)
        {
            data[i] = static_cast<char>(random_number() % alphabet);
        }
        const bool embedded = count <= size && test % 3;
        const size_type start = embedded ? random_number() % (size - count + 1) : 0;
        for (size_type i = 0; i < count; ++i)
        {
            needle[i] = embedded ? data[start + i] : static_cast<char>(random_number() % alphabet);
        }

        // 검색 구현과 별개로 한 글자씩 비교해서 정답을 구함
        size_type first = JoyStringView::npos;
        size_type last = JoyStringView::npos;
        for (size_type i = 0; i + count <= size; ++i)
        {
            size_type j = 0;
            while (j < count && data[i + j] == needle[j])
            {
                ++j;
            }
            if (j == count)
            {
                if (i >= index && first == JoyStringView::npos)
                {
                    first = i;
                }
                if (i <= index)
                {
                    last = i;
                }
            }
        }
        JoyStringView view(data, size);
        JoyStringView pattern(needle, count);
        if (view.find(pattern, index) != first || view.rfind(pattern, index) != last)
        {
            return false;
        }
    }
    return true;
}

template <typename... Types>
concept CanStore = requires { typename JoyOptional<Types...>; };

static_assert(!CanStore<>);
static_assert(!CanStore<int, int>);
static_assert(!CanStore<int&>);
static_assert(!CanStore<int[2]>);
static_assert(!CanStore<void>);
static_assert(!CanStore<const int>);
static_assert(!JoyUtility::Constructible<JoyOptional<int>, double>);
static_assert(!JoyUtility::Constructible<JoyOptional<int>, JoyUtility::InPlaceType<int>, double>);
static_assert(!JoyUtility::Constructible<JoyOptional<JoyString, JoyStringView>, const char*>);
static_assert(!JoyUtility::Constructible<JoyOptional<JoyStringView>, JoyString&&>);
static_assert(!JoyUtility::Constructible<JoyOptional<JoySpan<const int>>, JoyVector<int>&&>);
static_assert(!JoyUtility::CopyConstructible<JoyOptional<MoveOnly>>);
static_assert(JoyUtility::MoveConstructible<JoyOptional<MoveOnly>>);
static_assert(JoyUtility::NothrowConstructible<JoyOptional<int, JoyString>, JoyOptional<int, JoyString>&&>);
static_assert(sizeof(JoyOptional<int>) == 8);
static_assert(sizeof(JoyOptional<int, JoyString>) == 40);

constexpr bool test_optional_constant()
{
    auto number = JoyUtility::make_optional<int>(7);
    const JoyOptional<int, long> choice = 9L;
    if (!number || *number != 7 || choice.get<long>() != 9 || !choice.holds<long>() || choice != JoyOptional<int, long>(9L))
    {
        return false;
    }
    number.reset();
    return number == JoyUtility::nullopt && number.value_or(5) == 5;
}
static_assert(test_optional_constant());

struct Stubborn
{
    static inline int alive = 0;
    int value;

    explicit Stubborn(int n) : value(n)
    {
        if (n < 0)
        {
            throw 7;
        }
        ++alive;
    }
    Stubborn(const Stubborn&) = delete;
    Stubborn(Stubborn&&) = delete;
    ~Stubborn() noexcept { --alive; }
    Stubborn* operator&() = delete;
};

using Choice = JoyOptional<int, JoyString>;

Choice choice(int state)
{
    if (state == 1)
    {
        return 42;
    }
    if (state == 2)
    {
        return JoyString(80, 'x');
    }
    return JoyUtility::nullopt;
}
bool matches(const Choice& value, int state)
{
    if (!state)
    {
        return value.empty() && value.index() == Choice::npos && !value.get_if<int>() && !value.get_if<JoyString>();
    }
    if (state == 1)
    {
        return value.index() == 0 && value.get<int>() == 42 && !value.get_if<JoyString>();
    }
    return value.index() == 1 && !value.get_if<int>() && value.get<JoyString>() == JoyString(80, 'x');
}

bool test_optional()
{
    // 빈 방, 정수, 문자열 사이의 모든 이사 경로를 확인함
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            Choice a = choice(i);
            Choice b = choice(j);
            JoyUtility::swap(a, b);
            if (!matches(a, j) || !matches(b, i))
            {
                return false;
            }
            a = b;
            if (!matches(a, i) || !matches(b, i) || a != b)
            {
                return false;
            }
            a = choice(j);
            a = JoyUtility::move(a);
            a.swap(a);
            if (!matches(a, j))
            {
                return false;
            }
        }
    }

    Choice value = "hello";
    value.emplace<JoyString>(value.get<JoyString>());
    if (value.get<JoyString>() != "hello")
    {
        return false;
    }
    value = JoyString("new");
    const JoyString text("copied");
    value.get<JoyString>().reserve(128);
    char* address = value.get<JoyString>().data();
    value = "reuse the buffer";
    if (value.get<JoyString>().data() != address)
    {
        return false;
    }
    value = text;
    if (value.get<JoyString>().data() != address || value.get<JoyString>() != text)
    {
        return false;
    }

    JoyOptional<JoyVector<int>> vec(JoyUtility::in_place_type<JoyVector<int>>, 3, 7);
    vec->reserve(64);
    int* original = vec->data();
    const JoyVector<int> source(5, 8);
    vec = source;
    JoyOptional<JoySpan<int>> span(*vec);
    span->front() = 99;
    if (vec->data() != original || vec->front() != 99 || vec->size() != 5)
    {
        return false;
    }
    JoyOptional<JoyStringView> view(text);
    JoyOptional<JoyPair<int, JoyString>> pair;
    pair.emplace(1, "Joy");
    JoyVector<Choice> list;
    list.emplace_back(3);
    list.push_back(value);
    if (*view != "copied" || pair->second != "Joy" || list[1].get<JoyString>() != "copied")
    {
        return false;
    }

    JoyOptional<MoveOnly> moving;
    moving.emplace(8);
    auto moved = JoyUtility::move(moving);
    if (moved->value != 8 || !moving)
    {
        return false;
    }

    JoyOptional<int, Stubborn> hard;
    try
    {
        hard.emplace<Stubborn>(-1);
        return false;
    }
    catch (int error)
    {
        if (error != 7 || hard || Stubborn::alive)
        {
            return false;
        }
    }
    hard.emplace<Stubborn>(5);
    try
    {
        hard.emplace<Stubborn>(-1);
        return false;
    }
    catch (int error)
    {
        if (error != 7 || hard.get_if<Stubborn>()->value != 5 || Stubborn::alive != 1)
        {
            return false;
        }
    }
    hard.emplace<Stubborn>(9);
    if (hard.index() != 1 || hard.get<Stubborn>().value != 9 || Stubborn::alive != 1)
    {
        return false;
    }
    hard = 4;
    hard.reset();
    hard.reset();
    if (Stubborn::alive || hard)
    {
        return false;
    }

    JoyOptional<Strike> old(JoyUtility::in_place_type<Strike>, 1);
    JoyOptional<Strike> fresh(JoyUtility::in_place_type<Strike>, 2);
    Strike::fail = true;
    try
    {
        old = fresh;
        return false;
    }
    catch (int error)
    {
        Strike::fail = false;
        return error == 1 && old->value == 1 && fresh->value == 2;
    }
}

int main()
{
    if (!test_optional())
    {
        return 6;
    }
    if (!test_pair() || !test_pair_runtime())
    {
        return 5;
    }
    if (!test_span() || !test_span_sources())
    {
        return 4;
    }
    if (!test_vector() || Item::alive)
    {
        return 1;
    }
    if (!test_string())
    {
        return 2;
    }
    return test_search() ? 0 : 3;
}
