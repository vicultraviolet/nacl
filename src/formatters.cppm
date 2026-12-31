module;

#include <stdio.h>
#include <inttypes.h>

export module nacl:formatters;

import :types;
import :meta;
import :concepts;
import :utils;
import :ref;
import :option;
import :slice;
import :subrange;
import :string_slice;
import :string;
import :encoding;
import :format;

export namespace nacl {
    template<typename T>
    class Display<const T> {
    public:
        using ValueType = const T;

        [[nodiscard]] static String ToString(const T& x, StringSlice params) {
            return Display<T>::ToString(x, params);
        }
    };
    template<typename T>
    class Debug<const T> {
    public:
        using ValueType = const T;

        [[nodiscard]] static String ToString(const T& x, StringSlice params) {
            return Debug<T>::ToString(x, params);
        }
    };

    struct ParsedEncoding {
        TextEncoding encoding;
        Option<char> padding;
        bool do_prefix;
    };
    [[nodiscard]] Option<ParsedEncoding> ParseEncoding(StringSlice params) {
        bool do_prefix = params.starts_with(U'0');
        if (do_prefix)
            params = params.sub(1, 0);

        if (params.is_empty())
            return None();

        auto encoding = TextEncoding_FromFormat((char)params.ptr()[0]);
        if (encoding.is_none())
            return None();

        params = params.sub(1, 0);

        Option<char> padding = None();
        if (!params.is_empty())
            padding = Some((char)params.ptr()[0]);

        return Some(ParsedEncoding {
            .encoding = *encoding.ptr(),
            .padding = padding,
            .do_prefix = do_prefix
        });
    }
    [[nodiscard]] Option<u32> ParseFloatPrecision(StringSlice params) {
        auto chars = params.chars();

        if (chars.length() < 2 || chars[0] != '.')
            return None();

        u32 precision = 0;
        usize i = 1;
        while (i < chars.length() && chars[i] >= '0' && chars[i] <= '9') {
            precision = precision * 10 + (chars[i] - '0');
            i++;
        }

        return Some(precision);
    }

    [[nodiscard]] String FormatFloat(f64 x, StringSlice params) {
        auto parsed_precision = ParseFloatPrecision(params);
        int precision = parsed_precision.is_some() ? (int)*parsed_precision.ptr() : 6;

        // measured first, since large values don't fit in any reasonable fixed buffer
        usize length = (usize)snprintf(nullptr, 0, "%.*f", precision, x);

        auto out = String::Reserve(length + 1);
        snprintf((char*)out.ptr(), length + 1, "%.*f", precision, x);
        out.set_size(length);
        return out;
    }

    template<typename T>
    [[nodiscard]] String FormatEncodedInteger(T x, ParsedEncoding encoding) {
        ubyte bytes[sizeof(T)];
        usize offset = sizeof(T);

        for (usize i = 0; i < sizeof(T); i++) {
            bytes[i] = (ubyte)((x >> ((sizeof(T) - 1 - i) * 8)) & 0xFF);
            if (offset == sizeof(T) && bytes[i] != 0)
                offset = i;
        }

        if (offset == sizeof(T))
            offset = sizeof(T) - 1;

        auto active_bytes = NewSlice((const ubyte*)bytes + offset, sizeof(T) - offset);

        auto encoded = Encode(active_bytes, encoding.encoding, encoding.padding);

        if (!encoding.do_prefix)
            return encoded;

        if (encoding.padding.is_some())
            return Format("{0}({1})", TextEncoding_GetPrefix(encoding.encoding), encoded);
        else
            return Format("{0}{1}", TextEncoding_GetPrefix(encoding.encoding), encoded);
    }

    template<>
    class Display<bool> {
    public:
        using ValueType = bool;

        [[nodiscard]] static String ToString(bool x, StringSlice params) {
            if (x)
                return String::Of("true");
            else
                return String::Of("false");
        }
    };

    template<>
    class Debug<bool> {
    public:
        using ValueType = bool;

        [[nodiscard]] static String ToString(bool x, StringSlice params) {
            if (x)
                return String::Of("bool(1)");
            else
                return String::Of("bool(0)");
        }
    };

    template<typename T>
    struct IntegerMaxChars;
    template<>
    struct IntegerMaxChars<i8>  { constexpr static usize value = 4; };
    template<>
    struct IntegerMaxChars<u8>  { constexpr static usize value = 3; };
    template<>
    struct IntegerMaxChars<i16> { constexpr static usize value = 6; };
    template<>
    struct IntegerMaxChars<u16> { constexpr static usize value = 5; };
    template<>
    struct IntegerMaxChars<i32> { constexpr static usize value = 11; };
    template<>
    struct IntegerMaxChars<u32> { constexpr static usize value = 10; };
    template<>
    struct IntegerMaxChars<i64> { constexpr static usize value = 20; };
    template<>
    struct IntegerMaxChars<u64> { constexpr static usize value = 20; };

    template<typename T>
    constexpr usize k_IntegerMaxChars = IntegerMaxChars<T>::value;
} // export namespace nacl

#define NACL_IMPL_INTEGER_DISPLAY(TYPE, FMT) \
template<> \
class Display<TYPE> { \
public: \
    using ValueType = TYPE; \
    \
    [[nodiscard]] static String ToString(TYPE x, StringSlice params) { \
        auto parsed_encoding = ParseEncoding(params); \
        if (parsed_encoding.is_some()) \
            return FormatEncodedInteger<TYPE>(x, *parsed_encoding.ptr()); \
        \
        char chars[k_IntegerMaxChars<TYPE> + 1]; \
        usize length = (usize)snprintf(chars, sizeof(chars), "%" FMT, x); \
        return String::New(NewSlice((const char*)chars, length)); \
    } \
}

#define NACL_IMPL_INTEGER_DEBUG(TYPE, NAME, FMT) \
template<> \
class Debug<TYPE> { \
public: \
    using ValueType = TYPE; \
    \
    [[nodiscard]] static String ToString(TYPE x, StringSlice params) { \
        auto parsed_encoding = ParseEncoding(params); \
        if (parsed_encoding.is_some()) \
            return Format1(NAME "({})", FormatEncodedInteger<TYPE>(x, *parsed_encoding.ptr()), ""sv); \
        else \
            return Format1(NAME "({})", x, params); \
    } \
}

#define NACL_IMPL_INTEGER_FORMATTERS(TYPE, NAME, FMT) \
    NACL_IMPL_INTEGER_DISPLAY(TYPE, FMT); \
    NACL_IMPL_INTEGER_DEBUG(TYPE, NAME, FMT)

#define NACL_IMPL_FLOAT_DISPLAY(TYPE) \
template<> \
class Display<TYPE> { \
public: \
    using ValueType = TYPE; \
    \
    [[nodiscard]] static String ToString(TYPE x, StringSlice params) { \
        return FormatFloat((f64)x, params); \
    } \
}

#define NACL_IMPL_FLOAT_DEBUG(TYPE, NAME) \
template<> \
class Debug<TYPE> { \
public: \
    using ValueType = TYPE; \
    \
    [[nodiscard]] static String ToString(TYPE x, StringSlice params) { \
        return Format1(NAME "({})", x, params); \
    } \
}

#define NACL_IMPL_FLOAT_FORMATTERS(TYPE, NAME) \
    NACL_IMPL_FLOAT_DISPLAY(TYPE); \
    NACL_IMPL_FLOAT_DEBUG(TYPE, NAME)

export namespace nacl {
    NACL_IMPL_INTEGER_FORMATTERS(i8,  "i8",  PRId8);
    NACL_IMPL_INTEGER_FORMATTERS(i16, "i16", PRId16);
    NACL_IMPL_INTEGER_FORMATTERS(i32, "i32", PRId32);
    NACL_IMPL_INTEGER_FORMATTERS(i64, "i64", PRId64);
    NACL_IMPL_INTEGER_FORMATTERS(u8,  "u8",  PRIu8);
    NACL_IMPL_INTEGER_FORMATTERS(u16, "u16", PRIu16);
    NACL_IMPL_INTEGER_FORMATTERS(u32, "u32", PRIu32);
    NACL_IMPL_INTEGER_FORMATTERS(u64, "u64", PRIu64);

    NACL_IMPL_FLOAT_FORMATTERS(f32, "f32");
    NACL_IMPL_FLOAT_FORMATTERS(f64, "f64");

    template<typename T>
    class Display<T*> {
    public:
        using ValueType = T*;

        [[nodiscard]] static String ToString(T* x, StringSlice params) {
            if (params.is_empty())
                params = "0x"sv;

            return Display<usize>::ToString((usize)x, params);
        }
    };

    template<typename T>
    class Display<Ref<T>> {
    public:
        using ValueType = Ref<T>;

        [[nodiscard]] static String ToString(Ref<T> x, StringSlice params) {
            return Display<T*>::ToString(x.ptr(), params);
        }
    };

    template<typename T>
    class Debug<Ref<T>> {
    public:
        using ValueType = Ref<T>;

        [[nodiscard]] static String ToString(Ref<T> x, StringSlice params) {
            return Format1("Ref({})", x.ptr(), params);
        }
    };

    template<concepts::InputIterator It>
    class Display<Subrange<It>> {
    public:
        using ValueType = Subrange<It>;

        [[nodiscard]] static String ToString(Subrange<It> x, StringSlice params) {
            auto out = String::Of("[");

            bool do_pretty = params.starts_with(U'^');
            if (do_pretty)
                params = params.sub(1, 0);

            bool do_inner_debug = params.starts_with("*?"sv);
            if (do_inner_debug)
                params = params.sub(2, 0);

            for (auto it = x.begin(); it != x.end(); it++) {
                if (it != x.begin())
                    out += ", "sv;
                if (do_pretty)
                    out += "\n\t"sv;

                if (do_inner_debug)
                    out += Debug<typename It::ValueType>::ToString(*it, params);
                else
                    out += Display<typename It::ValueType>::ToString(*it, params);
            }

            if (do_pretty && x.begin() != x.end())
                out.push('\n');

            out.push(']');

            return out;
        }
    };

    template<concepts::InputIterator It>
    class Debug<Subrange<It>> {
    public:
        using ValueType = Subrange<It>;

        [[nodiscard]] static String ToString(Subrange<It> x, StringSlice params) {
            return Format("Subrange({0}, {1})", x.begin().ptr(), x.end().ptr());
        }
    };

    template<typename T>
    class Display<Slice<T>> {
    public:
        using ValueType = Slice<T>;

        [[nodiscard]] static String ToString(Slice<T> x, StringSlice params) {
            auto subrange = SubrangeOf(x);
            return Display<decltype(subrange)>::ToString(subrange, params);
        }
    };

    template<typename T>
    class Debug<Slice<T>> {
    public:
        using ValueType = Slice<T>;

        [[nodiscard]] static String ToString(Slice<T> x, StringSlice params) {
            return Format("Slice({0}, {1})", x.ptr(), x.length());
        }
    };

    template<typename T>
        requires concepts::Same<const T, const ubyte>
    class Display<Slice<T>> {
    public:
        using ValueType = Slice<T>;

        [[nodiscard]] static String ToString(Slice<T> x, StringSlice params) {
            auto parsed_encoding = ParseEncoding(params);
            if (parsed_encoding.is_none()) {
                auto subrange = SubrangeOf(x);
                return Display<decltype(subrange)>::ToString(subrange, params);
            }

            return Encode(x, parsed_encoding.ptr()->encoding, parsed_encoding.ptr()->padding);
        }
    };

    template<>
    class Display<StringSlice> {
    public:
        using ValueType = StringSlice;

        [[nodiscard]] static String ToString(StringSlice x, StringSlice params) {
            return String::From(x);
        }
    };

    template<>
    class Debug<StringSlice> {
    public:
        using ValueType = StringSlice;

        [[nodiscard]] static String ToString(StringSlice x, StringSlice params) {
            return Format("StringSlice({0}, {1})", x.ptr(), x.size());
        }
    };

    template<>
    class Display<String> {
    public:
        using ValueType = String;

        [[nodiscard]] static String ToString(const String& x, StringSlice params) {
            return x;
        }
    };

    template<>
    class Debug<String> {
    public:
        using ValueType = String;

        [[nodiscard]] static String ToString(const String& x, StringSlice params) {
            if (x.is_long())
                return Format("String(Long, data: {0}, size: {1}, max_size: {2})", x.ptr(), x.size(), x.max_size());
            else
            if (!x.is_empty())
                return Format("String(Short, size: {0})", x.size());
            else
                return Format("String(Empty)");
        }
    };
} // export namespace nacl
