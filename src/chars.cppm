export module nacl:chars;

import :types;
import :concepts;
import :ref;
import :option;
import :slice;
import :subrange;
import :utf8;

export namespace nacl {
    namespace chars {
        template<concepts::Character T>
        [[nodiscard]] constexpr Slice<T> Of(T* chars) {
            Ref<T> ref = RefOf(chars);
            return NewSlice(ref, utf8::GetStringSize(Ref<const T>(ref)));
        }

        template<typename T>
        [[nodiscard]] Option<typename T::Iterator>
        Find(T chars, typename T::ValueType c) {
            for (auto it = chars.begin(); it != chars.end(); it++) {
                if (*it == c)
                    return Some(it);
            }
            return None();
        }

        [[nodiscard]] Option<utf8::Iterator>
        FindRune(Subrange<utf8::Iterator> str, utf8rune rune) {
            for (auto it = str.begin(); it != str.end(); it++) {
                if (*it == rune)
                    return Some(it);
            }
            return None();
        }

        template<concepts::Character T>
        [[nodiscard]] constexpr bool IsTrimmable(T c) {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
        }
    } // namespace chars
} // export namespace nacl
