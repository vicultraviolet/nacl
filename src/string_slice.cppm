export module nacl:string_slice;

import :types;
import :concepts;
import :utils;
import :ref;
import :option;
import :slice;
import :subrange;
import :utf8;
import :chars;

export namespace nacl {
    class String;

    class StringSlice {
    public:
        using ValueType = utf8rune;
        using Iterator = utf8::Iterator;
        using ConstIterator = utf8::Iterator;
    public:
        template<concepts::Character T>
        [[nodiscard]] constexpr static StringSlice New(Slice<T> chars) {
            return StringSlice(chars);
        }
        template<concepts::Character T>
        [[nodiscard]] constexpr static StringSlice Of(const T* chars) {
            return StringSlice(chars::Of(chars));
        }
        [[nodiscard]] constexpr static StringSlice Of(const String& str);

        [[nodiscard]] constexpr auto at(usize i) const { return Iterator::New(m_Chars.ptr(), m_Chars.ptr() + size()) + i; }
        [[nodiscard]] constexpr auto begin(void) const { return Iterator::New(m_Chars.ptr(), m_Chars.ptr() + size()); }
        [[nodiscard]] constexpr auto end(void) const { return Iterator::New(m_Chars.ptr() + size(), m_Chars.ptr() + size()); }

        [[nodiscard]] constexpr utf8rune operator[](usize i) const { return *at(i); }

        [[nodiscard]] constexpr usize get_length(void) const { return utf8::GetStringLength(m_Chars); }
        [[nodiscard]] constexpr usize size(void) const { return m_Chars.length(); }
        [[nodiscard]] constexpr bool is_empty(void) const { return size() == 0; }

        [[nodiscard]] constexpr bool is_ascii(void) const { return utf8::IsCharsAscii(m_Chars); }

        [[nodiscard]] constexpr auto chars(void) const { return m_Chars; }
        [[nodiscard]] constexpr auto ref(void) const { return m_Chars.ref(); }
        [[nodiscard]] constexpr auto ptr(void) const { return m_Chars.ptr(); }

        [[nodiscard]] constexpr bool starts_with(StringSlice _match) const {
            auto in = SubrangeOf(m_Chars);
            auto match = SubrangeOf(_match.m_Chars);
            return in.starts_with(match);
        }
        [[nodiscard]] constexpr bool ends_with(StringSlice _match) const {
            auto in = SubrangeOf(m_Chars).reverse();
            auto match = SubrangeOf(_match.m_Chars).reverse();
            return in.starts_with(match);
        }

        [[nodiscard]] constexpr bool starts_with(utf8rune rune) const {
            if (is_empty())
                return false;

            return *begin() == rune;
        }
        [[nodiscard]] constexpr bool ends_with(utf8rune rune) const {
            if (is_empty())
                return false;

            usize i = size() - 1;
            while (i > 0 && (ptr()[i] & 0xC0) == 0x80)
                i--;

            if (utf8::GetCharLength(ptr()[i]) != size() - i)
                return false;

            return *Iterator::New(ptr() + i, ptr() + size()) == rune;
        }

        [[nodiscard]] constexpr StringSlice sub(isize begin, isize end) const {
            return New(m_Chars.sub(begin, end));
        }
        [[nodiscard]] constexpr StringSlice substr(isize begin, isize end) const {
            Iterator first = at(As<usize>(begin));
            Iterator last  = first + As<usize>(get_length() - begin - end);

            return New(NewSlice(first.ptr(), As<usize>(last.ptr() - first.ptr())));
        }

        template<typename F>
        constexpr void split(StringSlice delimiter, F&& callback) const {
            if (delimiter.is_empty()) {
                Preserve<F>(callback)(*this);
                return;
            }

            usize start = 0;

            for (usize i = 0; i + delimiter.size() <= size(); ) {
                bool match = true;
                for (usize j = 0; j < delimiter.size(); j++) {
                    if (ptr()[i + j] != delimiter.ptr()[j]) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    Preserve<F>(callback)(sub(start, size() - i));
                    i += delimiter.size();
                    start = i;
                } else {
                    i++;
                }
            }
            if (start <= size())
                Preserve<F>(callback)(sub(start, 0));
        }
        template<typename F>
        constexpr void split(utf8rune delimiter, F&& callback) const {
            auto encoded = utf8::Encode(delimiter);
            auto slice = New(SliceOf(encoded));
            split(slice, Preserve<F>(callback));
        }

        [[nodiscard]] constexpr StringSlice trim_start(void) const {
            if (is_empty())
                return *this;

            usize i = 0;
            for (utf8char c : m_Chars) {
                if (!chars::IsTrimmable(c))
                    break;

                i++;
            }

            return sub(i, 0);
        }
        [[nodiscard]] constexpr StringSlice trim_end(void) const {
            if (is_empty())
                return *this;

            usize i = 0;
            for (auto it = m_Chars.rbegin(); it != m_Chars.rend(); it++) {
                if (!chars::IsTrimmable(*it))
                    break;

                i++;
            }

            return sub(0, i);
        }
        [[nodiscard]] constexpr StringSlice trim(void) const { return trim_start().trim_end(); }

        [[nodiscard]] constexpr Option<Iterator> find(StringSlice match, usize start = 0) const {
            auto needle = NewSubrange(at(start), end());
            auto haystack = NewSubrange(match.begin(), match.end());
            return needle.find(haystack);
        }
        [[nodiscard]] constexpr Option<Iterator> find(utf8rune rune, usize start = 0) const {
            return chars::FindRune(
                NewSubrange(at(start), end()),
                rune
            );
        }

        [[nodiscard]] constexpr bool contains(StringSlice match, usize start = 0) const {
            return find(match, start).is_some();
        }
        [[nodiscard]] constexpr bool contains(utf8rune rune, usize start = 0) const {
            return find(rune, start).is_some();
        }
    private:
        template<concepts::Character T>
        constexpr explicit StringSlice(Slice<T> chars)
        : m_Chars((Slice<const utf8char>)chars)
        {}
    private:
        Slice<const utf8char> m_Chars;
    };

    [[nodiscard]] constexpr bool operator==(StringSlice lhs, StringSlice rhs) {
        if (lhs.size() != rhs.size())
            return false;

        auto it1 = lhs.begin();
        auto it2 = rhs.begin();

        for (usize i = 0; i < lhs.size(); i++) {
            if (lhs.ptr()[i] != rhs.ptr()[i])
                return false;
        }

        return true;
    }
    [[nodiscard]] constexpr bool operator!=(StringSlice lhs, StringSlice rhs) {
        return !(lhs == rhs);
    }

    template<concepts::Character T>
    [[nodiscard]] constexpr bool operator==(StringSlice lhs, const T* rhs) {
        return lhs == StringSlice::Of(rhs);
    }
    template<concepts::Character T>
    [[nodiscard]] constexpr bool operator==(const T* lhs, StringSlice rhs) {
        return StringSlice::Of(lhs) == rhs;
    }
    template<concepts::Character T>
    [[nodiscard]] constexpr bool operator!=(StringSlice lhs, const T* rhs) {
        return !(lhs == rhs);
    }
    template<concepts::Character T>
    [[nodiscard]] constexpr bool operator!=(const T* lhs, StringSlice rhs) {
        return !(lhs == rhs);
    }

    namespace string_literals {
    #ifdef __clang__
        #pragma clang diagnostic push
        #pragma clang diagnostic ignored "-Wuser-defined-literals"
    #endif // __clang__

        [[nodiscard]] constexpr StringSlice operator""sv(const char* chars, usize size) {
            return StringSlice::New(NewSlice(RefOf(chars), size));
        }

        [[nodiscard]] constexpr StringSlice operator""sv(const utf8char* chars, usize size) {
            return StringSlice::New(NewSlice(RefOf(chars), size));
        }

    #ifdef __clang__
        #pragma clang diagnostic pop
    #endif // __clang__
    } // namespace string_literals
    using namespace string_literals;
} // export namespace nacl
