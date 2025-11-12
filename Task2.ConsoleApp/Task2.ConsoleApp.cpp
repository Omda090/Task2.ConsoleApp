// Task2.ConsoleApp.cpp : This file contains the 'main' function. Program execution begins and ends there.

// main.cpp  (C++20)
#include <iostream>
#include <memory>
#include <cstddef>
#include <stdexcept>


// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu



namespace DataPatrol
{
    // ============================================================
    // 1) IEnumerator<T> — iterates over a collection
    // ============================================================
    template <typename T>
    struct IEnumerator
    {
        virtual ~IEnumerator() = default;
        // Gets the element at the current position
        virtual T Current() = 0;
        // Advances to next element; returns false if end
        virtual bool MoveNext() = 0;
        // Resets before the first element
        virtual void Reset() = 0;
    };

    // ============================================================
    // 2) IEnumerable<T> — exposes an enumerator
    // ============================================================

    template <typename T>
    struct IEnumerable
    {
        virtual ~IEnumerable() = default;
        // Caller takes ownership (per assignment), so we allocate
        virtual IEnumerator<T>* GetEnumerator() = 0;
    };

    // Forward declarations of enumerators
    template <typename T>
    class SpanEnumerator;

    template <typename T>
    class ReadOnlySpanEnumerator;

    // ============================================================
    // 3) Span<T> — non-owning, read/write view over contiguous data
    // ============================================================
    template <typename T>
    struct Span : public IEnumerable<T>
    {
    public:
        // A constructor: from pointer + length
        Span(T* data, int length) : _data(data), _length(length)
        {
            if (length < 0) throw std::out_of_range("Span length must be >= 0");
        }

        // Returns the internal buffer/memory (read/write)
        T* Data() { return _data; }

        // Returns the internal buffer/memory for readonly contexts
        const T* Data() const { return _data; }

        // Returns the length of the span
        int Length() const { return _length; }

        // Whether the span points to an empty buffer
        bool IsEmpty() const { return _length == 0; }

        // Operator[] (read/write)
        T& operator[](int index)
        {
            if (index < 0 || index >= _length) throw std::out_of_range("index");
            return _data[index];
        }

        // Operator[] (read-only)
        const T& operator[](int index) const
        {
            if (index < 0 || index >= _length) throw std::out_of_range("index");
            return _data[index];
        }

        // Returns an enumerator that iterates over the span elements
        IEnumerator<T>* GetEnumerator() override
        {
            return new SpanEnumerator<T>(_data, _length);
        }

    private:
        T* _data = nullptr;
        int _length = 0;
    };

    // ============================================================
    // ReadOnlySpan<T> — non-owning, read-only view over contiguous data
    // ============================================================
    template <typename T>
    struct ReadOnlySpan : public IEnumerable<T>
    {
    public:
        ReadOnlySpan(const T* data, int length) : _data(data), _length(length)
        {
            if (length < 0) throw std::out_of_range("ReadOnlySpan length must be >= 0");
        }

        // read-only accessors
        const T* Data() const { return _data; }
        int  Length() const { return _length; }
        bool IsEmpty() const { return _length == 0; }

        // operator[] read-only
        const T& operator[](int index) const
        {
            if (index < 0 || index >= _length) throw std::out_of_range("index");
            return _data[index];
        }

        // Returns an enumerator (read-only values are returned by value)
        IEnumerator<T>* GetEnumerator() override
        {
            return new ReadOnlySpanEnumerator<T>(_data, _length);
        }

    private:
        const T* _data = nullptr;
        int      _length = 0;
    };

    // ============================================================
    // 4) Enumerators
    // ============================================================

    // Iterates over a Span<T> (read/write storage, but Current returns by value)
    template <typename T>
    class SpanEnumerator : public IEnumerator<T>
    {
    public:
        SpanEnumerator(T* data, int length) : _data(data), _length(length) { Reset(); }
        ~SpanEnumerator() override = default;

        T Current() override
        {
            if (_index < 0 || _index >= _length) throw std::out_of_range("enumerator not on element");
            return _data[_index]; // return by value
        }

        bool MoveNext() override
        {
            if (_index + 1 < _length) { ++_index; return true; }
            return false;
        }

        void Reset() override { _index = -1; }

    private:
        T* _data = nullptr;
        int _length = 0;
        int _index = -1; // before first element
    };

    // Iterates over a ReadOnlySpan<T>
    template <typename T>
    class ReadOnlySpanEnumerator : public IEnumerator<T>
    {
    public:
        ReadOnlySpanEnumerator(const T* data, int length) : _data(data), _length(length) { Reset(); }
        ~ReadOnlySpanEnumerator() override = default;

        T Current() override
        {
            if (_index < 0 || _index >= _length) throw std::out_of_range("enumerator not on element");
            return _data[_index]; // return by value (still read-only for caller)
        }

        bool MoveNext() override
        {
            if (_index + 1 < _length) { ++_index; return true; }
            return false;
        }

        void Reset() override { _index = -1; }

    private:
        const T* _data = nullptr;
        int      _length = 0;
        int      _index = -1;
    };

} // namespace DataPatrol

// ============================================================
// 5) Demo in main()
// ============================================================
int main()
{
    using namespace DataPatrol;

    int numbers[]{ 4, 8, 15, 16, 23, 42 };
    const int len = static_cast<int>(std::size(numbers));

    // Create a Span<int> over the array
    Span<int> span(numbers, len);

    // Use the enumerator returned by Span
    // (wrap raw pointer in unique_ptr for automatic delete)
    std::unique_ptr<IEnumerator<int>> it(span.GetEnumerator());

    std::cout << "Span contents: ";
    while (it->MoveNext())
    {
        std::cout << it->Current() << ' ';
    }
    std::cout << "\n";

    // Reset and iterate again (to show Reset works)
    it->Reset();
    std::cout << "Again: ";
    while (it->MoveNext())
    {
        std::cout << it->Current() << ' ';
    }
    std::cout << "\n";

    // ReadOnlySpan demo (over same data)
    ReadOnlySpan<int> rospan(numbers, len);
    std::unique_ptr<IEnumerator<int>> it2(rospan.GetEnumerator());
    std::cout << "ReadOnlySpan contents: ";
    while (it2->MoveNext())
    {
        std::cout << it2->Current() << ' ';
    }
    std::cout << "\n";

    return 0;
}
