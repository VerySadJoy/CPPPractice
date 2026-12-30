#ifndef JOYVECTOR_TPP
#define JOYVECTOR_TPP

#include "JoyVector.h" // 헤더 가드가 알아서 방어해줄듯 ㅋ

// --------------------------------------------------------- 버퍼 코드 시작 ---------------------------------------------------------

// 저의 개쩌는 아이디어를 들어보십시오 휴먼.
// 1차원 배열 메모리를 논리적으로 3등분해서 관리하는 겁니다. 22세기 메모리라면 더 좋은 방법이 있을겁니다.
// 인덱스: [ 0 ][ 1 ][ 2 ] | [ 3 ][ 4 ] | [ 5 ][ 6 ][ 7 ][ 8 ][ 9 ]
// 구역: < -- - Prefix---> | <--Middle--> | <--------Suffix-------->
template <JoyVectorBoy T>
struct JoyVector<T>::Buffer : Storage
{
    pointer data = nullptr;

    // 새로 할당받은 버퍼가 담을 수 있는 최대 원소 개수입니다.
    size_type capacity;

    // 나는 이 변수들을 메모리 재할당 중 객체가 생성된 3개의 겹치지 않는 구간을 추적하여,
    // 도중에 예외가 발생했을 때 이미 생성된 객체들만 정확히 소멸시키기 위해 기록한다. 고로 존재한다. - 조이
    size_type middle_begin = 0;
    size_type middle_count = 0;
    size_type prefix_count = 0;
    size_type suffix_count = 0;

    // 버퍼를 생성할 때 총 용량과 중간 구역 시작점을 설정하고,
    // JoyVector::allocate(cap, data)를 호출해 메모리를 확보
    explicit Buffer(size_type newCapcity, size_type middle = 0) : capacity(newCapcity), middle_begin(middle)
    {
        unsigned char* address = JoyVector::allocate(newCapcity, data);
        if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        {
            this->storage = address;
        }
    }

    // 소멸자! 이얏호우! 죽어!
    ~Buffer() noexcept
    {
        // 소유권을 넘긴 버퍼는 정리할 필요 없음
        if (!data)
        {
            return;
        }

        // 중간 구역이 끝나는 지점(data + middle_begin + middle_count)부터, 실제로 생성된 개수(suffix_count)만큼만 소멸자를 호출
        JoyUtility::destroy_n(data + middle_begin + middle_count, suffix_count);

        // 맨 앞(data)부터 prefix_count개만큼 소멸자를 호출
        JoyUtility::destroy_n(data, prefix_count);

        // data + middle_begin부터 middle_count개만큼 소멸자를 호출
        JoyUtility::destroy_n(data + middle_begin, middle_count);

        // 객체들의 소멸자 호출이 모두 끝났으므로, 빌려온 메모리를 다시 주인님께 최종 반납
        delete[] this->raw(data);
    }

    // 이 버퍼 객체를 복사하거나 대입하는 것은 불법
    // 메모리 소유권을 관리하는 객체가 복사되면
    // 나중에 같은 메모리를 두 번 delete[] 하는 대참사가 터지고 가정이 파탄나고 인생이 무너지고 아무튼 안 좋음
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    // 데이터 삽입? 생성? 멤버 함수 3총사!
    // construct_at 도중에 T의 생성자가 예외를 던지면
    // 바로 다음 줄인 ++prefix_count는 실행되지 않음!
    // 즉, 실패한 객체는 카운트되지 않음!
    template <typename... Args>
    void prefix(Args&&... args)
    {
        // 맨 앞(0)부터 차례대로 객체를 생성
        // 첫 호출 시 data + 0에 만들고 prefix_count가 1이 됨
        // 다음 호출 시 data + 1에 만듬
        JoyUtility::construct_at(data + prefix_count, JoyUtility::forward<Args>(args)...);
        ++prefix_count;
    }

    void copy_prefix(const_pointer source, size_type count)
    {
        if constexpr (JoyUtility::Arithmetic<T>)
        {
            // 기본형은 복사 도중 예외가 없어서 마지막에 한 번만 기록함
            for (size_type i = 0; i < count; ++i)
            {
                ::new (JoyUtility::Placement{}, data + i) T(source[i]);
            }
            prefix_count = count;
        }
        else
        {
            for (size_type i = 0; i < count; ++i)
            {
                prefix(source[i]);
            }
        }
    }

    template <typename... Args>
    void middle(Args&&... args)
    {
        // 미리 정해둔 중간 시작점(middle_begin)부터 차례대로 새 데이터를 생성
        JoyUtility::construct_at(data + middle_begin + middle_count, JoyUtility::forward<Args>(args)...);
        ++middle_count;
    }

    template <typename... Args>
    void suffix(Args&&... args)
    {
        // 중간 데이터들이 모두 채워진 바로 다음 칸부터 기존 뒷부분 데이터를 생성
        JoyUtility::construct_at(data + middle_begin + middle_count + suffix_count, JoyUtility::forward<Args>(args)...);
        ++suffix_count;
    }
};

// --------------------------------------------------------- 버퍼 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 메모리 관리용 코드? 적절한 이름을 못찾음 코드 시작 ---------------------------------------------------------

// 이 벡터가 감당할 수 있는 최대 한계선 계산
// JoyVector의 이론 상 한계선임
template <JoyVectorBoy T>
constexpr auto JoyVector<T>::max_size() noexcept -> size_type
{
    // 대충 계산 설명
    // static_cast<size_type>(-1) <- size_type의 최댓값
    // / 2 <- 포인터 간의 거리를 계산할 때 오버플로우가 나지 않도록 절반으로 제한
    // - (alignof(T) - 1) <- 나중에 메모리 정렬을 맞추기 위해 추가로 더할 여유 공간만큼 빼두기
    // / sizeof(T) <- 총 바이트 수를 원소 하나의 크기로 나누어 최종 개수?를 구하기
    return (static_cast<size_type>(-1) / 2 - (alignof(T) - 1)) / sizeof(T);
}
// 주인님으로부터 빈 땅을 사고, 건물 지을 위치 맞추기
template <JoyVectorBoy T>
auto JoyVector<T>::allocate(size_type capacity, pointer& data) -> unsigned char*
{
    JoyUtility::require<JoyUtility::LengthError>(capacity <= max_size());

    // 어떤 미친새기가 0개를 요청해! 캬아아악!
    if (!capacity)
    {
        data = nullptr;
        return nullptr;
    }

    // 정상적인 경우
    if constexpr (alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
    {
        unsigned char* storage = new unsigned char[capacity * sizeof(T)];
        data = reinterpret_cast<pointer>(storage);
        // 추가 계산 없이 할당받은 storage 주소를 그대로 data로 사용
        return storage;
    }
    // 분탕충이 입력을 넣은 경우
    else
    {
        static_assert(sizeof(size_type) >= sizeof(void*), "Fuck You!");

        constexpr size_type alignment = alignof(T);
        // 본 new로는 정렬이 어긋날 수 있으므로, 일부러 alignment - 1 바이트만큼 땅을 더 넓게 잡아봄
        unsigned char* storage = new unsigned char[capacity * sizeof(T) + alignment - 1];

        const size_type address = reinterpret_cast<size_type>(storage);
        // 가장 가까운 정렬 배수 주소까지 몇 바이트를 뒤로 밀어야 하는지 계산
        const size_type offset = (alignment - address % alignment) % alignment;

        data = reinterpret_cast<pointer>(storage + offset);
        // 실제 객체가 시작될 깨끗한 주소를 세팅하고, 나중에 delete[] 할 때 쓸 원본 주소 storage를 반환
        return storage;
    }
}
template <JoyVectorBoy T>
void JoyVector<T>::check_invariant() const noexcept
{
    JoyUtility::require<JoyUtility::InvariantViolation>(_size <= _capacity && _capacity <= max_size());
    JoyUtility::require<JoyUtility::InvariantViolation>((_data == nullptr) == (_capacity == 0));
    const size_type address = reinterpret_cast<size_type>(_data);
    JoyUtility::require<JoyUtility::InvariantViolation>(!_capacity || address % alignof(T) == 0);
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
    {
        JoyUtility::require<JoyUtility::InvariantViolation>((this->storage == nullptr) == (_capacity == 0));
        // 정렬 때문에 밀린 주소도 처음 할당한 패딩 안에 있어야 함
        const size_type base = reinterpret_cast<size_type>(this->storage);
        JoyUtility::require<JoyUtility::InvariantViolation>(address >= base && address - base < alignof(T));
    }
}
// 전입신고
// reallocate나 insert 같은 작업이 100% 성공했을 때만 마지막에 호출되는 마무리 함수
template <JoyVectorBoy T>
void JoyVector<T>::commit(Buffer& buffer, size_type new_size) noexcept
{
    check_invariant();
    JoyUtility::require<JoyUtility::InvariantViolation>(new_size <= buffer.capacity);
    JoyUtility::require<JoyUtility::InvariantViolation>(new_size == buffer.prefix_count + buffer.middle_count + buffer.suffix_count);

    // 틀딱 객체들을 파괴하고 틀딱 메모리를 반납
    JoyUtility::destroy_n(_data, _size);
    delete[] this->raw(_data);

    // 벡터의 멤버 변수들이 buffer가 새로 만든 메모리와 크기를 가리키도록 교체
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
    {
        this->storage = buffer.storage;
    }
    _data = buffer.data;
    _size = new_size;
    _capacity = buffer.capacity;

    buffer.data = nullptr;
    check_invariant();
}
// 더 큰 집으로 이사!
template <JoyVectorBoy T>
void JoyVector<T>::reallocate(size_type new_capacity)
{
    check_invariant();
    JoyUtility::require<JoyUtility::InvariantViolation>(new_capacity >= _size);

    JoyUtility::require<JoyUtility::LengthError>(new_capacity <= max_size());

    if (new_capacity == _capacity)
    {
        return;
    }

    // new_capacity만큼 새 메모리를 확보
    Buffer buffer(new_capacity);

    // 기존 배열에 있던 원소들을 0번부터 차례대로 새 버퍼에 생성
    // 루프 도중 예외가 생기면? ㅈ댄다!
    // 겠냐 ㅋㅋ
    // reallocate 함수가 즉시 중단되면서 지역 변수인 buffer의 소멸자가 호출
    // 방금 옮기던 새 객체들과 새 메모리를 처형하고 기존 _data는 보존됨
    // 라고 생각했으나 복사할 수 없고 이동 생성자가 예외를 던질 수 있는 타입에서는 예외가 발생함
    // 괜찮음 그거까지는 보장안해줘도 됨
    if constexpr (JoyUtility::Arithmetic<T>)
    {
        buffer.copy_prefix(_data, _size);
    }
    else
    {
        for (size_type i = 0; i < _size; ++i)
        {
            buffer.prefix(JoyUtility::move_if_noexcept(_data[i]));
        }
    }

    // 모든 원소가 무사히 새 버퍼로 넘어갔다면, 이제 기존 집을 허물고 새 집으로 주소를 바꿈
    // 전입신고 성공!
    commit(buffer, _size);
}
// 공간이 부족할 때 얼마나 늘릴지 결정하는 칭구
template <JoyVectorBoy T>
auto JoyVector<T>::growth_for(size_type minimum) const noexcept -> size_type
{
    return JoyUtility::growth_for(_capacity, minimum, max_size());
}

// --------------------------------------------------------- 적절한 이름을 못찾음 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 생성자 & 소멸자 & ETC 코드 시작 ---------------------------------------------------------

// 아무 데이터도 없는 빈 벡터 생성자
template <JoyVectorBoy T>
JoyVector<T>::JoyVector() noexcept : _data(nullptr), _size(0), _capacity(0)
{
}
// 크기 지정 기본 초기화 생성자
template <JoyVectorBoy T>
JoyVector<T>::JoyVector(size_type count) requires JoyUtility::Constructible<T> : JoyVector()
{
    // count칸짜리 임시 안전 버퍼
    Buffer buffer(count);

    // 기본 생성자를 count번 실행
    // 예외 나도 소멸자가 처형해줄거야
    // 난 믿어, 신뢰의 코딩
    for (size_type i = 0; i < count; ++i)
    {
        buffer.prefix();
    }

    // 모두 성공하면 버퍼의 소유권을 가져와!
    // 이 차는 이제 제겁니다. 제 마음대로 할 수 있습니다.
    commit(buffer, count);
}
// 크기 + 초기값 지정 생성자
// 아까 위에꺼랑 똑같음, 따라서 주석은 없다
template <JoyVectorBoy T>
JoyVector<T>::JoyVector(size_type count, const_reference value) requires JoyUtility::CopyConstructible<T> : JoyVector() {
    Buffer buffer(count);

    for (size_type i = 0; i < count; ++i)
    {
        // 복사 생성자로 원소들을 채워 넣기
        // requires CopyConstructible<T> 조건이 붙어 있어 복사가 안 되는 타입은 컴파일 단계에서 막혀야함(희망 사항)
        buffer.prefix(value);
    }

    commit(buffer, count);
}
// 그냥 소멸자입니다
template <JoyVectorBoy T>
JoyVector<T>::~JoyVector() noexcept
{
    // 현재 들어있는 _size개의 원소들의 소멸자 호출
    JoyUtility::destroy_n(_data, _size);

    // 주인님에게 원시 메모리 반납
    delete[] this->raw(_data);
}
// 복사 생성자
// 복사본에선 원본이 비워둔 공간까지 할당할 필요 없음
template <JoyVectorBoy T>
JoyVector<T>::JoyVector(const JoyVector& other) requires JoyUtility::CopyConstructible<T> : JoyVector()
{
    other.check_invariant();
    Buffer buffer(other._size);

    buffer.copy_prefix(other._data, other._size);

    commit(buffer, other._size);
}
// 이동 생성자
// 벡터의 자원을 복사 없이 통째로 뺏어오는 괴도 루팡식 생성자
template <JoyVectorBoy T>
JoyVector<T>::JoyVector(JoyVector&& other) noexcept : _data(other._data), _size(other._size), _capacity(other._capacity)
{
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
    {
        this->storage = other.storage;
        other.storage = nullptr;
    }
    other._data = nullptr;
    other._size = 0;
    other._capacity = 0;
}

// --------------------------------------------------------- 생성자 & 소멸자 & ETC 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 대입 연산자 코드 시작 ---------------------------------------------------------

// 복사 대입 연산자
template <JoyVectorBoy T>
auto JoyVector<T>::operator=(const JoyVector& other) -> JoyVector& requires JoyUtility::CopyConstructible<T>
{
    if (this != &other)
    {
        check_invariant();
        other.check_invariant();

        // 복사 중 예외가 나지 않을 때만 기존 원소를 덮어씀
        if constexpr (JoyUtility::NothrowCopyConstructible<T> && JoyUtility::NothrowCopyAssignable<T>)
        {
            if (other._size <= _capacity)
            {
                const_pointer source = other._data;
                const size_type common = JoyUtility::min(_size, other._size);
                for (size_type i = 0; i < common; ++i)
                {
                    _data[i] = source[i];
                }
                for (size_type i = common; i < other._size; ++i)
                {
                    JoyUtility::construct_at(_data + i, source[i]);
                }
                if (_size > common)
                {
                    JoyUtility::destroy_n(_data + common, _size - common);
                }
                _size = other._size;
                return *this;
            }
        }

        JoyVector temp(other);
        swap(temp);
    }

    return *this;
}
// 이동 대입 연산자
// 직접 내 메모리를 지우고 새로 채우는 위험한 수작업 대신
// 완성된 임시 객체를 먼저 만든 뒤 포인터만 swap
// 옛날 것은 temp가 죽을 때 알아서 치우게 만들기
template <JoyVectorBoy T>
auto JoyVector<T>::operator=(JoyVector&& other) noexcept -> JoyVector&
{
    if (this != &other)
    {
        JoyVector temp(JoyUtility::move(other));
        swap(temp);
    }

    return *this;
}

// --------------------------------------------------------- 대입 연산자 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 원소 접근자 코드 시작 ---------------------------------------------------------

// 여긴 주석 안답니다
// 원소 접근자 정도는 뭐 알아서 이해하세요
template <JoyVectorBoy T>
auto JoyVector<T>::operator[](size_type index) noexcept -> reference
{
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return _data[index];
}
template <JoyVectorBoy T>
auto JoyVector<T>::operator[](size_type index) const noexcept -> const_reference
{
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    return _data[index];
}
template <JoyVectorBoy T>
auto JoyVector<T>::at(size_type index) noexcept -> reference
{
    return (*this)[index];
}
template <JoyVectorBoy T>
auto JoyVector<T>::at(size_type index) const noexcept -> const_reference
{
    return (*this)[index];
}
template <JoyVectorBoy T>
auto JoyVector<T>::front() noexcept -> reference
{
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[0];
}
template <JoyVectorBoy T>
auto JoyVector<T>::front() const noexcept -> const_reference
{
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[0];
}

template <JoyVectorBoy T>
auto JoyVector<T>::back() noexcept -> reference {
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[_size - 1];
}
template <JoyVectorBoy T>
auto JoyVector<T>::back() const noexcept -> const_reference
{
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    return _data[_size - 1];
}
template <JoyVectorBoy T>
auto JoyVector<T>::data() noexcept -> pointer
{
    return _data;
}
template <JoyVectorBoy T>
auto JoyVector<T>::data() const noexcept -> const_pointer
{
    return _data;
}

// --------------------------------------------------------- 원소 접근자 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 아 이름 뭐라하지 상태 및 용량 조회 및 제어 코드? 시작 ---------------------------------------------------------

// 여기도 굳이 주석 안답니다
// 알아서 이해하세요 한줄짜리 함수들이 태반인데
template <JoyVectorBoy T>
auto JoyVector<T>::size() const noexcept -> size_type
{
    return _size;
}
template <JoyVectorBoy T>
auto JoyVector<T>::capacity() const noexcept -> size_type
{
    return _capacity;
}
template <JoyVectorBoy T>
bool JoyVector<T>::empty() const noexcept
{
    return _size == 0;
}
template <JoyVectorBoy T>
void JoyVector<T>::reserve(size_type new_capacity)
{
    JoyUtility::require<JoyUtility::LengthError>(new_capacity <= max_size());

    if (new_capacity > _capacity)
    {
        reallocate(new_capacity);
    }
}
template <JoyVectorBoy T>
void JoyVector<T>::shrink_to_fit()
{
    if (_capacity > _size)
    {
        reallocate(_size);
    }
}

// --------------------------------------------------------- 상태 및 용량 조회 및 제어 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 데이터 추가 / 삽입/ 삭제 코드 시작 ---------------------------------------------------------

// 이 함수는 이름 그대로 clear합니다
// 아주 좋은 녀석이죠
template <JoyVectorBoy T>
void JoyVector<T>::clear() noexcept
{
    check_invariant();
    JoyUtility::destroy_n(_data, _size);
    _size = 0;
}
// 메모리가 꽉 찼거나 대입이 불가능해서 새 메모리를 할당하면서 특정 index에 새 원소를 끼워 넣는 함수
// Buffer의 하드캐리쇼를 보도록
template <JoyVectorBoy T>
template <typename... Args>
auto JoyVector<T>::grow_insert(size_type index, size_type new_capacity, Args&&... args) -> reference
{
    // 새 메모리를 확보하고 index를 중간 구역 시작점으로 설정!
    // 가상의 코드 리뷰어: ??? 이거 왜 먼저 만들죠?
    // Answer: vec.push_back(vec[0])
    // 자기 자신의 기존 원소를 참조해서 새 원소를 추가하는 씹 분탕충들 용
    // 기존 원소들을 먼저 이동시켜 버리면 vec[0]이 빈 껍데기가 되어 데이터가 깨지므로
    // 반드시 새 원소를 먼저 안전하게 생성하는거
    Buffer buffer(new_capacity, index);
    buffer.middle(JoyUtility::forward<Args>(args)...);

    // 새 원소 생성이 성공하면, index 앞부분과 뒷부분의 기존 원소들을 새 버퍼로 옮김! 이사간다!
    for (size_type i = 0; i < index; ++i)
    {
        buffer.prefix(JoyUtility::move_if_noexcept(_data[i]));
    }

    for (size_type i = index; i < _size; ++i)
    {
        buffer.suffix(JoyUtility::move_if_noexcept(_data[i]));
    }

    // 모든 이사가 끝나면 새 메모리를 확정
    commit(buffer, _size + 1);
    return _data[index]; // 안녕하세요 저는 반환입니다
}
// 벡터의 맨 끝에 새 원소를 추가하되, 임시 객체를 따로 만들지 않고 할당된 메모리 공간에 직접 생성자를 호출해서 넣는 애
template <JoyVectorBoy T>
template <typename... Args>
    requires JoyUtility::Constructible<T, Args...>
auto JoyVector<T>::emplace_back(Args&&... args) -> reference
{
    check_invariant();
    JoyUtility::require<JoyUtility::LengthError>(_size < max_size());

    // 공간이 꽉 찼을 때
    if (_size == _capacity)
    {
        // 2배!
        // 맨 끝 인덱스 위치에 새 객체를 생성한 뒤 기존 데이터들을 이사시키고 결과를 반환
        return grow_insert(_size, growth_for(_size + 1), JoyUtility::forward<Args>(args)...);
    }

    // 여유 공간이 있을 때
    pointer result = JoyUtility::construct_at(_data + _size, JoyUtility::forward<Args>(args)...);
    // 객체 생성이 무사히 끝난 다음에 원소 개수 1 증가
    // 어차피 예외터지면 construct_at에서 함수가 뒤져서 여기까지 못옴 ㅋ
    ++_size;
    return *result;
}
// 이미 존재하는 변수를 복사해서 벡터의 맨 뒤에 넣을 때 호출
// 실제 메모리 확인, 재할당, 객체 생성 로직을 중복해서 짜지 않고 emplace_back에 그대로 넘겨 쌀먹함
// value가 const T& 타입이므로 내부적으로 T의 복사 생성자가 호출
template <JoyVectorBoy T>
void JoyVector<T>::push_back(const_reference value) requires JoyUtility::CopyConstructible<T>
{
    emplace_back(value);
}
// 넘긴 변수의 자원을 이동해서 벡터의 맨 뒤에 넣을 때 호출
template <JoyVectorBoy T>
void JoyVector<T>::push_back(T&& value) requires JoyUtility::MoveConstructible<T>
{
    // value가 L-value 판정이라
    // R-value Reference로 잠시 성전환하느라 살짝 이상하게 보이는거임
    emplace_back(JoyUtility::move(value));
}
// 그냥 맨 뒤의 원소 제거용
template <JoyVectorBoy T>
void JoyVector<T>::pop_back() noexcept
{
    check_invariant();
    JoyUtility::require<JoyUtility::EmptyContainer>(!empty());
    // capacity가 줄어들진 않음
    JoyUtility::destroy_at(_data + --_size);
}
// 벡터의 특정 index 위치에 새 원소를 직접 생성하여 끼워 넣는 함수
template <JoyVectorBoy T>
template <typename... Args>
    requires JoyUtility::Constructible<T, Args...>
auto JoyVector<T>::emplace(size_type index, Args&&... args) -> reference
{
    if (index == _size)
    {
        return emplace_back(JoyUtility::forward<Args>(args)...);
    }

    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);
    JoyUtility::require<JoyUtility::LengthError>(_size < max_size());

    if (_size == _capacity)
    {
        return grow_insert(index, growth_for(_size + 1), JoyUtility::forward<Args>(args)...);
    }

    // 복사 가능한 타입은 대입 실패로 원본이 바뀌는 경로를 피함
    if constexpr (JoyUtility::NothrowAssignable<T> || (!JoyUtility::CopyConstructible<T> && JoyUtility::MoveAssignable<T>))
    {
        // 벡터 내부에 이미 있는 원소를 참조해서 삽입하는 아까 설명한 그 케이스때매 또 temp를 만들고... 이하 생략
        T temp(JoyUtility::forward<Args>(args)...);

        JoyUtility::construct_at(_data + _size, JoyUtility::move_if_noexcept(_data[_size - 1]));

        // 뒤에서부터 한 칸씩 밀고 덮어쓰기
        // 앞에서부터 덮어쓰면 데이터가 지워짐
        try
        {
            for (size_type i = _size - 1; i > index; --i)
            {
                JoyUtility::assign_if_noexcept(_data[i], _data[i - 1]);
            }
            JoyUtility::assign_if_noexcept(_data[index], temp);
        }
        catch (...)
        {
            // 만약 뒤로 밀어내는 대입 도중에 예외가 발생하면
            // 2단계에서 추가로 생성했던 _data[_size] 객체만 소멸자로 파괴하여
            // 벡터의 원소 개수와 메모리 상태를 예외 발생 전과 똑같이 복구한 뒤 예외를 다시 던지기
            // Die를 던지고 싶지만 벡터의 잘못이 아니라, 사용자가 넣은 객체 T의 복사/대입 연산자 내부에서 발생한 예외일 거 같으니 봐줌
            // 삽입 도중 예외가 발생하면? size와 capacity가 유지되더라도 내용은 바뀔 수 있다는 반례를 발견함
            // 알빠노
            JoyUtility::destroy_at(_data + _size);
            throw;
        }

        ++_size;
        return _data[index];
    }
    else if constexpr (noexcept(T(JoyUtility::move_if_noexcept(_data[0]))))
    {
        // 생성이 실패할 수 있는 temp부터 만들어야 중간에 빈칸이 안 남음
        T temp(JoyUtility::forward<Args>(args)...);
        for (size_type i = _size; i > index; --i)
        {
            JoyUtility::construct_at(_data + i, JoyUtility::move_if_noexcept(_data[i - 1]));
            JoyUtility::destroy_at(_data + i - 1);
        }
        JoyUtility::construct_at(_data + index, JoyUtility::move_if_noexcept(temp));
        ++_size;
        return _data[index];
    }
    else
    {
        // 현재 용량 그대로 새 Buffer를 만들어 prefix / middle / suffix에 생성자로만 조립한 뒤 통째로 교체
        // 개꼼수임
        return grow_insert(index, _capacity, JoyUtility::forward<Args>(args)...);
    }
}
// 삽입입니다.
template <JoyVectorBoy T>
void JoyVector<T>::insert(size_type index, const_reference value) requires JoyUtility::CopyConstructible<T>
{
    emplace(index, value);
}
// 삽입입니다.
template <JoyVectorBoy T>
void JoyVector<T>::insert(size_type index, T&& value) requires JoyUtility::MoveConstructible<T>
{
    emplace(index, JoyUtility::move(value));
}
// 벡터의 특정 index 위치에 있는 원소를 삭제하고, 그 뒤에 있는 원소들을 한 칸씩 앞으로 당겨 빈자리를 메우는 용
template <JoyVectorBoy T>
void JoyVector<T>::erase(size_type index)
{
    check_invariant();
    JoyUtility::require<JoyUtility::OutOfRange>(index < _size);

    // 지우려는 원소가 맨 마지막 원소면 걍 pop이랑 다를 바가 없음
    // 즉시 쌀먹
    if (index == _size - 1)
    {
        pop_back();
        return;
    }

    // 삽입과 같은 기준으로 원본을 보존함
    if constexpr (JoyUtility::NothrowAssignable<T> || (!JoyUtility::CopyConstructible<T> && JoyUtility::MoveAssignable<T>))
    {
        // 삭제할 인덱스부터 앞에서부터 뒤로 순서대로 진행
        for (size_type i = index; i < _size - 1; ++i)
        {
            JoyUtility::assign_if_noexcept(_data[i], _data[i + 1]);
        }
        pop_back();
    }
    else if constexpr (noexcept(T(JoyUtility::move_if_noexcept(_data[0]))))
    {
        // 예외 없이 빈칸을 채울 수 있으면 새 버퍼가 필요 없음
        JoyUtility::destroy_at(_data + index);
        for (size_type i = index + 1; i < _size; ++i)
        {
            JoyUtility::construct_at(_data + i - 1, JoyUtility::move_if_noexcept(_data[i]));
            JoyUtility::destroy_at(_data + i);
        }
        --_size;
    }
    else
    {
        Buffer buffer(_capacity);

        for (size_type i = 0; i < _size; ++i)
        {
            if (i != index)
            {
                buffer.prefix(JoyUtility::move_if_noexcept(_data[i]));
            }
        }

        commit(buffer, _size - 1);
    }
}
// 헬퍼 함수임 ㅋㅋ
template <JoyVectorBoy T>
template <typename... Args>
void JoyVector<T>::grow_resize(size_type new_size, const Args&... args)
{
    check_invariant();
    JoyUtility::require<JoyUtility::LengthError>(new_size <= max_size());

    // 크기를 줄이거나 유지할 때
    // 걍 뒤에 있는 애들은 처형
    // 아쉬운거지 그래서 줄을 빨리 서야함
    if (new_size <= _size)
    {
        if (new_size < _size)
        {
            JoyUtility::destroy_n(_data + new_size, _size - new_size);
            _size = new_size;
        }
        return;
    }

    // 현재 capacity보다 늘릴 때
    // 더 큰 새 집으로 이사하면서 새 원소들을 뒤에 붙이는 과정이 필요
    if (new_size > _capacity)
    {
        // Buffer를 준비!
        Buffer buffer(growth_for(new_size), _size);

        // 새 원소들 생성
        for (size_type i = _size; i < new_size; ++i)
        {
            buffer.middle(args...);
        }

        for (size_type i = 0; i < _size; ++i)
        {
            buffer.prefix(JoyUtility::move_if_noexcept(_data[i]));
        }

        commit(buffer, new_size);
        return;
    }
    // 기존 capacity 안에서 크기를 늘릴 때
    size_type constructed = 0;

    try
    {
        // 기존 끝부터 목표 크기까지 차례대로 객체를 생성하면서
        // 몇 개까지 성공했는지 constructed 변수에 기록
        for (size_type i = _size; i < new_size; ++i)
        {
            JoyUtility::construct_at(_data + i, args...);
            ++constructed;
        }
    }
    catch (...)
    {
        // 아 Die 던지고 싶다
        JoyUtility::destroy_n(_data + _size, constructed);
        throw;
    }

    _size = new_size;
}
// 알아서 이해 ㄱ
template <JoyVectorBoy T>
void JoyVector<T>::resize(size_type new_size) requires JoyUtility::Constructible<T>
{
    grow_resize(new_size);
}
template <JoyVectorBoy T>
void JoyVector<T>::resize(size_type new_size, const_reference value) requires JoyUtility::CopyConstructible<T>
{
    grow_resize(new_size, value);
}
// 그냥 스왑이야 이건
// this랑 other을 서로 맞바꾸는거야!
// 뭐하러 모든걸 옮겨! 4개만 하는거야! 소유권 교환에 한해서 O(1) 성공!
template <JoyVectorBoy T>
void JoyVector<T>::swap(JoyVector& other) noexcept
{
    check_invariant();
    other.check_invariant();
    if constexpr (alignof(T) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
    {
        JoyUtility::swap(this->storage, other.storage);
    }
    JoyUtility::swap(_data, other._data);
    JoyUtility::swap(_size, other._size);
    JoyUtility::swap(_capacity, other._capacity);
}

// --------------------------------------------------------- 데이터 추가 / 삽입/ 삭제 코드 끝 ---------------------------------------------------------



// --------------------------------------------------------- 반복자 코드 시작 ---------------------------------------------------------

// 여기 코드는 쉬움
// 알아서 이해 ㄱㄱ
template <JoyVectorBoy T>
auto JoyVector<T>::begin() noexcept -> pointer
{
    return _data;
}
template <JoyVectorBoy T>
auto JoyVector<T>::end() noexcept -> pointer
{
    // 마지막 원소의 바로 다음 칸 주소
    return _size ? _data + _size : _data;
}
template <JoyVectorBoy T>
auto JoyVector<T>::begin() const noexcept -> const_pointer
{
    return _data;
}
template <JoyVectorBoy T>
auto JoyVector<T>::end() const noexcept -> const_pointer
{
    // 마지막 원소의 바로 다음 칸 주소
    return _size ? _data + _size : _data;
}
template <JoyVectorBoy T>
auto JoyVector<T>::cbegin() const noexcept -> const_pointer
{
    return begin();
}
template <JoyVectorBoy T>
auto JoyVector<T>::cend() const noexcept -> const_pointer
{
    return end();
}

// --------------------------------------------------------- 반복자 코드 끝 ---------------------------------------------------------

#endif