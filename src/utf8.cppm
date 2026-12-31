module;

#include <stdio.h>
#include <string.h>

export module nacl:utf8;

import :types;
import :utils;
import :concepts;
import :niche;
import :ref;
import :slice;
import :subrange;
import :bounded_list;

export namespace nacl {
    namespace utf8 {
        template<concepts::Character T>
        [[nodiscard]] constexpr usize GetCharLength(T _c) {
            auto c = (ubyte)_c;

            if ((c & 0x80) == 0)
                return 1;
            if ((c & 0xE0) == 0xC0)
                return 2;
            if ((c & 0xF0) == 0xE0)
                return 3;
            if ((c & 0xF8) == 0xF0)
                return 4;

            return 0;
        }
        // bytes that belong to the character at `ptr`: never 0, never past `end`
        template<concepts::Character T>
        [[nodiscard]] constexpr usize GetCharStep(const T* ptr, const T* end) {
            usize length = GetCharLength(*ptr);
            usize step = 1;
            while (step < length && ptr + step != end && ((ubyte)ptr[step] & 0xC0) == 0x80)
                step++;
            return step;
        }

        template<concepts::Character T>
        [[nodiscard]] constexpr bool IsCharsAscii(Slice<const T> chars) {
            for (auto c : chars) {
                if (GetCharLength(c) != 1)
                    return false;
            }
            return true;
        }
        template<concepts::Character T>
        [[nodiscard]] constexpr usize GetStringLength(Slice<const T> chars) {
            usize length = 0;

            for (usize i = 0; i < chars.length(); i += GetCharStep(chars.ptr() + i, chars.ptr() + chars.length()))
                length++;

            return length;
        }
        template<concepts::Character T>
        [[nodiscard]] constexpr usize GetStringSize(Ref<const T> chars) {
            return strlen((const char*)chars.ptr());
        }

        [[nodiscard]] BoundedList<ubyte, 4> Encode(utf8rune rune) {
            auto bytes = BoundedList<ubyte, 4>::Empty();

            if (rune < 0x80) {
                bytes.add_to_back(rune);
            } else
            if (rune < 0x800) {
                bytes.add_to_back(0xC0 | (rune >> 6));
                bytes.add_to_back(0x80 | (rune & 0x3F));
            } else
            if (rune < 0x10000) {
                bytes.add_to_back(0xE0 | (rune >> 12));
                bytes.add_to_back(0x80 | ((rune >> 6) & 0x3F));
                bytes.add_to_back(0x80 | (rune & 0x3F));
            } else
            if (rune < 0x110000) {
                bytes.add_to_back(0xF0 | (rune >> 18));
                bytes.add_to_back(0x80 | ((rune >> 12) & 0x3F));
                bytes.add_to_back(0x80 | ((rune >> 6) & 0x3F));
                bytes.add_to_back(0x80 | (rune & 0x3F));
            }

            return bytes;
        }
        [[nodiscard]] utf8rune Decode(Slice<const ubyte> ch) {
            switch (ch.length()) {
                case 1: // ascii
                    return (utf8rune)(ch[0]);
                case 2:
                    return
                        (utf8rune)(ch[0] & 0x1F) << 6 |
                        (utf8rune)(ch[1] & 0x3F);
                case 3:
                    return
                        (utf8rune)(ch[0] & 0x0F) << 12 |
                        (utf8rune)(ch[1] & 0x3F) << 6  |
                        (utf8rune)(ch[2] & 0x3F);
                case 4:
                    return
                        (utf8rune)(ch[0] & 0x07) << 18 |
                        (utf8rune)(ch[1] & 0x3F) << 12 |
                        (utf8rune)(ch[2] & 0x3F) << 6  |
                        (utf8rune)(ch[3] & 0x3F);
                default:
                    return 0xFFFD;
            }
        }

        void PrintChars(Slice<const ubyte> chars) {
            for (auto c : chars)
                putchar((const char)c);
        }
        void PrintRune(utf8rune rune) {
            auto chars = Encode(rune);
            for (auto c : chars)
                putchar((const char)c);
        }

        class Iterator {
       	public:
       	    using ValueType = utf8rune;
        public:
            [[nodiscard]] static constexpr Iterator New(Ref<const utf8char> ref, Ref<const utf8char> end) {
                return Iterator(ref.ptr(), end.ptr());
            }
            [[nodiscard]] static constexpr Iterator New(const utf8char* ptr, const utf8char* end) {
                return Iterator(ptr, end);
            }

      		constexpr auto& operator++(void) {
      		    m_Ptr += current_char_step();
                return *this;
      		}
      		constexpr auto operator++(int) {
      		    auto temp = *this;
     			m_Ptr += current_char_step();
               	return temp;
      		}

            constexpr auto operator+(usize x) const {
                auto it = *this;
                for (usize i = 0; i < x; i++)
                    it++;
                return it;
            }
            constexpr auto& operator+=(usize x) {
                *this = *this + x;
                return *this;
            }

      		[[nodiscard]] utf8rune operator*(void) const {
      		    usize step = current_char_step();
                if (step != current_char_length())
                    return 0xFFFD;

      		    return Decode(NewSlice(Transmute<const ubyte*>(m_Ptr), step));
      		}

      		[[nodiscard]] constexpr Ref<const utf8char> ref(void) const { return RefOf(m_Ptr); }
      		[[nodiscard]] constexpr const utf8char* ptr(void) const { return m_Ptr; }

      		//[[nodiscard]] constexpr Reversed reverse(void) const { return m_Ref; }

      		[[nodiscard]] constexpr bool operator==(Iterator other) const { return m_Ptr == other.m_Ptr; }
      		[[nodiscard]] constexpr bool operator!=(Iterator other) const { return m_Ptr != other.m_Ptr; }
      		[[nodiscard]] constexpr bool operator> (Iterator other) const { return m_Ptr >  other.m_Ptr; }
      		[[nodiscard]] constexpr bool operator< (Iterator other) const { return m_Ptr <  other.m_Ptr; }
      		[[nodiscard]] constexpr bool operator>=(Iterator other) const { return m_Ptr >= other.m_Ptr; }
      		[[nodiscard]] constexpr bool operator<=(Iterator other) const { return m_Ptr <= other.m_Ptr; }

      		[[nodiscard]] constexpr usize current_char_length(void) const { return GetCharLength(*m_Ptr); }
      		[[nodiscard]] constexpr usize current_char_step(void) const { return GetCharStep(m_Ptr, m_End); }
        private:
            constexpr Iterator(const utf8char* ptr, const utf8char* end)
            : m_Ptr(ptr), m_End(end)
            {}
       	private:
            const utf8char* m_Ptr;
            const utf8char* m_End;
        };

        void Print(Subrange<Iterator> str) {
            for (auto it = str.begin().ptr(); it != str.end().ptr(); it++)
                putchar(*it);
        }
    } // namespace utf8

    template<>
    struct NicheTraits<utf8::Iterator> {
        static constexpr auto None(void) { return utf8::Iterator::New(nullptr, nullptr); }
        static constexpr bool IsSome(utf8::Iterator it) { return it.ptr() != nullptr; }
    };
} // export namespace nacl
