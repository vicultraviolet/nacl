module;

#include "./macros.hpp"
#include <string.h>
#include <stdlib.h>

export module nacl:string;

import :types;
import :utils;
import :concepts;
import :ref;
import :option;
import :aligned_heap_allocator;
import :slice;
import :utf8;
import :chars;
import :string_slice;

export namespace nacl {
    constexpr usize k_ShortStringMaxSize = 23;

    class String {
    public:
        using ValueType = utf8rune;
        using Iterator = utf8::Iterator;
        using ConstIterator = utf8::Iterator;
    public:
        [[nodiscard]] static String Empty(void) {
            return String();
        }

        [[nodiscard]] static String Reserve(usize capacity) {
            String str;
            str.reserve(capacity);
            return str;
        }

        template<concepts::Character T>
        [[nodiscard]] static String New(Slice<T> chars) {
            String str;
            str.set(chars);
            return str;
        }

        [[nodiscard]] static String From(StringSlice slice) {
            return New(slice.chars());
        }

        template<concepts::Character T>
        [[nodiscard]] static String Of(const T* chars) {
            String str;
            str.set(chars::Of(chars));
            return str;
        }

        ~String(void) {
            AsRvalue(*this).discard();
        }

        String(const String& other) {
            _empty();
            if (!other.is_empty())
                set(other.chars());
        }
        String& operator=(const String& other) {
            if (this == &other)
                return *this;

            clear();
            if (!other.is_empty())
                set(other.chars());

            return *this;
        }

        String(String&& other) noexcept {
            memcpy((void*)this, (void*)&other, sizeof(String));
            other._empty();
        }
        String& operator=(String&& other) noexcept {
            if (this == &other)
                return *this;

            clear();
            if (m_IsLong)
                m_Allocator.dealloc(RefOf(m_Long.data), m_Long.max_size);

            memcpy((void*)this, (void*)&other, sizeof(String));
            other._empty();

            return *this;
        }

        [[nodiscard]] constexpr operator StringSlice(void) const {
            return StringSlice::New(chars());
        }

        [[nodiscard]] constexpr auto at(usize i) const { return Iterator::New(ptr(), ptr() + size()) + i; }
        [[nodiscard]] constexpr auto begin(void) const { return Iterator::New(ptr(), ptr() + size()); }
        [[nodiscard]] constexpr auto end(void) const { return Iterator::New(ptr() + size(), ptr() + size()); }

        [[nodiscard]] constexpr utf8rune operator[](usize i) const { return *at(i); }
        template<concepts::Character T>
        [[nodiscard]] String operator+(Slice<T> chars) const { return cat(chars); }
        template<concepts::Character T>
        [[nodiscard]] String operator+(T c) const { return cat(c); }

        [[nodiscard]] String operator+(const String& other) const { return cat(other.chars()); }
        [[nodiscard]] String operator+(StringSlice str) const { return cat(str); }

        template<concepts::Character T>
        String& operator+=(Slice<T> chars) { append(chars); return *this; }
        template<concepts::Character T>
        String& operator+=(T c) { push(c); return *this; }

        String& operator+=(const String& other) { append(other.chars()); return *this; }
        String& operator+=(StringSlice str) { append(str); return *this; }

        [[nodiscard]] constexpr bool starts_with(StringSlice match) const {
            return StringSlice(*this).starts_with(match);
        }
        [[nodiscard]] constexpr bool ends_with(StringSlice match) const {
            return StringSlice(*this).ends_with(match);
        }

        [[nodiscard]] constexpr bool starts_with(utf8rune rune) const {
            return StringSlice(*this).starts_with(rune);
        }
        [[nodiscard]] constexpr bool ends_with(utf8rune rune) const {
            return StringSlice(*this).ends_with(rune);
        }

        [[nodiscard]] constexpr StringSlice sub(isize begin, isize end) const {
            return StringSlice(*this).sub(begin, end);
        }
        [[nodiscard]] constexpr StringSlice substr(isize begin, isize end) const {
            return StringSlice(*this).substr(begin, end);
        }

        template<typename F>
        constexpr void split(StringSlice delimiter, F&& callback) const {
            StringSlice(*this).split(delimiter, Preserve<F>(callback));
        }
        template<typename F>
        constexpr void split(utf8rune delimiter, F&& callback) const {
            StringSlice(*this).split(delimiter, Preserve<F>(callback));
        }

        [[nodiscard]] constexpr StringSlice trim_start(void) const {
            return StringSlice(*this).trim_start();
        }
        [[nodiscard]] constexpr StringSlice trim_end(void) const {
            return StringSlice(*this).trim_end();
        }
        [[nodiscard]] constexpr StringSlice trim(void) const {
            return StringSlice(*this).trim();
        }

        [[nodiscard]] constexpr Option<Iterator> find(StringSlice match, usize start = 0) const {
            return StringSlice(*this).find(match, start);
        }
        [[nodiscard]] constexpr Option<Iterator> find(utf8rune rune, usize start = 0) const {
            return StringSlice(*this).find(rune, start);
        }

        [[nodiscard]] constexpr bool contains(StringSlice match, usize start = 0) const {
            return StringSlice(*this).contains(match, start);
        }
        [[nodiscard]] constexpr bool contains(utf8rune rune, usize start = 0) const {
            return StringSlice(*this).contains(rune, start);
        }

        template<concepts::Character T>
        [[nodiscard]] String cat(Slice<T> chars) const {
            String str;
            str.reserve(max_size() + chars.length() + 2);
            str.set_data(this->chars());
            str.set_data(chars, size());
            return str;
        }
        [[nodiscard]] String cat(StringSlice str) const { return cat(str.chars()); }

        template<concepts::Character T>
        [[nodiscard]] String cat(T c) const {
            String str;
            str.reserve(max_size() + 4);
            str.set_data(this->chars());
            *(str.ptr() + str.size()) = c;
            str.set_size(size() + 1);
            return str;
        }

        template<concepts::Character T>
        void append(Slice<T> chars) {
            grow(chars.length() + 2);
            set_data(chars, size());
        }

        void append(StringSlice str) { append(str.chars()); }

        template<concepts::Character T>
        void push(T c) {
            usize char_length = utf8::GetCharLength(c);
            char_length = char_length == 0 ? 1 : char_length;

            if ((size() + char_length) > max_size())
                reserve(max_size() + 4);

            *(ptr() + size()) = c;
            set_size(size() + 1);
        }

        template<concepts::Character T>
        void set_data(Slice<T> chars, usize offset = 0) {
            memcpy(ptr() + offset, chars.ptr(), chars.length());
            set_size(chars.length() + offset);
        }
        template<concepts::Character T>
        void set(Slice<T> chars, usize offset = 0) {
            reserve(chars.length());
            set_data(chars, offset);
        }

        void clear(void) {
            set_size(0);
        }

        void set_size(usize new_size) {
            if (m_IsLong)
                m_Long.size = new_size;
            else
                m_Short.size = new_size;
        }

        void reserve(usize new_max_size) {
            NACL_ASSERT(new_max_size >= size(),
                "Could not reserve memory for String: new max_size is less than current size!");

            if (new_max_size <= k_ShortStringMaxSize) {
                if (!m_IsLong)
                    return;
            }

            if (new_max_size == max_size())
                return;

            auto new_data = m_Allocator.alloc(new_max_size);
            if (m_IsLong) {
                memcpy(new_data.ptr(), m_Long.data, m_Long.size);
                m_Allocator.dealloc(RefOf(m_Long.data), m_Long.max_size);
            } else {
                memcpy(new_data.ptr(), m_Short.data, m_Short.size);
                m_Long.size = m_Short.size;
            }
            m_IsLong = true;
            m_Long.data = new_data.ptr();
            m_Long.max_size = new_max_size;
        }
        void grow(usize n) {
            reserve(max_size() + n);
        }
        void grow_by(float r) {
            reserve(As<usize>(max_size() * r + 0.5f));
        }

        void discard(void) && {
            clear();
            if (m_IsLong)
                m_Allocator.dealloc(RefOf(m_Long.data), m_Long.max_size);
            _empty();
        }

        [[nodiscard]] constexpr bool is_ascii(void) const { return utf8::IsCharsAscii(chars()); }

        [[nodiscard]] constexpr usize size(void) const {
            if (m_IsLong)
                return m_Long.size;
            else
                return m_Short.size;
        }
        [[nodiscard]] constexpr bool is_empty(void) const { return size() == 0; }

        [[nodiscard]] constexpr usize get_length(void) const {
            if (is_empty())
                return 0;
            else
                return utf8::GetStringLength(chars());
        }

        [[nodiscard]] constexpr usize max_size(void) const {
            if (m_IsLong)
                return m_Long.max_size;
            else
                return k_ShortStringMaxSize;
        }

        [[nodiscard]] constexpr utf8char* ptr(void) {
            if (m_IsLong)
                return m_Long.data;
            else
                return m_Short.data;
        }
        [[nodiscard]] constexpr const utf8char* ptr(void) const {
            if (m_IsLong)
                return m_Long.data;
            else
                return m_Short.data;
        }

        [[nodiscard]] constexpr Slice<utf8char> chars(void) {
            if (m_IsLong)
                return NewSlice(m_Long.data, m_Long.size);
            else
                return NewSlice(m_Short.data, m_Short.size);
        }
        [[nodiscard]] constexpr Slice<const utf8char> chars(void) const {
            if (m_IsLong)
                return NewSlice(m_Long.data, m_Long.size);
            else
                return NewSlice(m_Short.data, m_Short.size);
        }

        [[nodiscard]] constexpr Ref<utf8char> ref(void) { return RefOf(ptr()); }
        [[nodiscard]] constexpr Ref<const utf8char> ref(void) const { return RefOf(ptr()); }

        [[nodiscard]] constexpr bool is_long(void)  const { return m_IsLong; }
        [[nodiscard]] constexpr bool is_short(void) const { return !m_IsLong; }

        [[nodiscard]] constexpr bool operator==(const String& other) const {
            return StringSlice(*this) == StringSlice(other);
        }
        [[nodiscard]] constexpr bool operator!=(const String& other) const {
            return !(*this == other);
        }
        [[nodiscard]] constexpr bool operator==(StringSlice s) const {
            return StringSlice(*this) == s;
        }
        [[nodiscard]] constexpr bool operator!=(StringSlice s) const {
            return !(*this == s);
        }
    private:
        void _empty(void) { memset((void*)this, 0, sizeof(String)); }

        String(void) { _empty(); }
    private:
        union {
            struct {
                utf8char* data;
                usize size, max_size;
            } m_Long;
            struct {
                usize size;
                utf8char data[k_ShortStringMaxSize];
            } m_Short;
            struct {
                ubyte padding_[sizeof(usize) + k_ShortStringMaxSize];
                bool m_IsLong;
            };
        };
        NACL_NO_UNIQUE_ADDRESS Allocator<utf8char> m_Allocator = Allocator<utf8char>::New();
    };

    [[nodiscard]] constexpr StringSlice StringSlice::Of(const String& str) {
        return StringSlice::New(str.chars());
    }

    namespace string_literals {
    #ifdef __clang__
        #pragma clang diagnostic push
        #pragma clang diagnostic ignored "-Wuser-defined-literals"
    #endif // __clang__

        [[nodiscard]] String operator""s(const char* chars, usize size) {
            return String::New(NewSlice(RefOf(chars), size));
        }

        [[nodiscard]] String operator""s(const utf8char* chars, usize size) {
            return String::New(NewSlice(RefOf(chars), size));
        }

    #ifdef __clang__
        #pragma clang diagnostic pop
    #endif // __clang__
    } // namespace string_literals
    using namespace string_literals;
} // export namespace nacl
