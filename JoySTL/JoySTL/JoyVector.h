#ifndef JOYVECTOR_H
#define JOYVECTOR_H

#include "JoyUtility.h"

// C++ 20이라고 가정합니다. x64만 가정합니다.
// 나는 이 모든 코드를 단 한줄로 압축할 수 있는 경이로운 증명을 찾았으나 여백이 좁아 적지 않는다
// 정답은 template<class T> using JoyVector = std::vector<T>; 이거임 ㅋㅋ

// 이 namespace는 마술을 다룹니다
// 표준 라이브러리를 사용하는 것은 원시인답지 못합니다.

// 과거의 흔적 기념품으로 보존
namespace JoyVectorMagic = JoyUtility;

template <typename T>
concept JoyVectorBoy = JoyUtility::unqualified<T> && JoyUtility::NothrowDestructible<T>
&& (JoyUtility::CopyConstructible<T> || JoyUtility::MoveConstructible<T>);

namespace JoyUtility::Detail
{
    // 정렬 때문에 주소가 밀릴 때만 할당 원본을 따로 저장함
    template <typename T, bool = (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)>
    struct VectorStorage
    {
        unsigned char* storage = nullptr;

        unsigned char* raw(T*) const noexcept
        {
            return storage;
        }
    };

    template <typename T>
    struct VectorStorage<T, false>
    {
        unsigned char* raw(T* data) const noexcept
        {
            return reinterpret_cast<unsigned char*>(data);
        }
    };
}

template <JoyVectorBoy T>
class JoyVector : private JoyUtility::Detail::VectorStorage<T>
{
public:
    using value_type = T;
    using size_type = JoyUtility::size_type;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;

private:
    struct Buffer;

    using Storage = JoyUtility::Detail::VectorStorage<T>;
    pointer _data;
    size_type _size;
    size_type _capacity;

    void check_invariant() const noexcept;
    static unsigned char* allocate(size_type capacity, pointer& data);
    void commit(Buffer& buffer, size_type new_size) noexcept;
    void reallocate(size_type new_capacity);
    size_type growth_for(size_type minimum) const noexcept;

    template <typename... Args>
    reference grow_insert(size_type index, size_type new_capacity, Args&&... args);

    template <typename... Args>
    void grow_resize(size_type new_size, const Args&... args);

public:
    JoyVector() noexcept;
    explicit JoyVector(size_type count) requires JoyUtility::Constructible<T>;
    JoyVector(size_type count, const_reference value) requires JoyUtility::CopyConstructible<T>;

    ~JoyVector() noexcept;
    JoyVector(const JoyVector& other) requires JoyUtility::CopyConstructible<T>;
    JoyVector(JoyVector&& other) noexcept;

    JoyVector& operator=(const JoyVector& other) requires JoyUtility::CopyConstructible<T>;
    JoyVector& operator=(JoyVector&& other) noexcept;

    reference operator[](size_type index) noexcept;
    const_reference operator[](size_type index) const noexcept;
    reference at(size_type index) noexcept;
    const_reference at(size_type index) const noexcept;
    reference front() noexcept;
    const_reference front() const noexcept;
    reference back() noexcept;
    const_reference back() const noexcept;

    pointer data() noexcept;
    const_pointer data() const noexcept;
    size_type size() const noexcept;
    size_type capacity() const noexcept;
    static constexpr size_type max_size() noexcept;
    bool empty() const noexcept;

    void reserve(size_type new_capacity);
    void shrink_to_fit();
    void clear() noexcept;

    template <typename... Args>
        requires JoyUtility::Constructible<T, Args...>
    reference emplace_back(Args&&... args);

    void push_back(const_reference value) requires JoyUtility::CopyConstructible<T>;
    void push_back(T&& value) requires JoyUtility::MoveConstructible<T>;
    void pop_back() noexcept;

    template <typename... Args>
        requires JoyUtility::Constructible<T, Args...>
    reference emplace(size_type index, Args&&... args);

    void insert(size_type index, const_reference value) requires JoyUtility::CopyConstructible<T>;
    void insert(size_type index, T&& value) requires JoyUtility::MoveConstructible<T>;

    void erase(size_type index);
    void resize(size_type new_size) requires JoyUtility::Constructible<T>;
    void resize(size_type new_size, const_reference value) requires JoyUtility::CopyConstructible<T>;

    void swap(JoyVector& other) noexcept;

    pointer begin() noexcept;
    pointer end() noexcept;
    const_pointer begin() const noexcept;
    const_pointer end() const noexcept;
    const_pointer cbegin() const noexcept;
    const_pointer cend() const noexcept;
};

namespace JoyUtility::Detail
{
    template <JoyVectorBoy T> inline constexpr bool owns_buffer<JoyVector<T>> = true;
}

#include "JoyVector.tpp"
#endif
