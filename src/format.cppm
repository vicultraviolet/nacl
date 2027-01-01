module;

#include "./macros.hpp"
#include <stdio.h>

export module nacl:format;

import :types;
import :utils;
import :ref;
import :slice;
import :subrange;
import :utf8;
import :string_slice;
import :string;

export namespace nacl {
    template<typename T>
    class Display {
    public:
        [[nodiscard]] static String ToString(const T& x, StringSlice params) {
            static_assert(false, "Display<T> is not implemented!");
            return String::Of("[Unimplemented Display]");
        }
    };

    template<typename T>
    class Debug {
    public:
        [[nodiscard]] static String ToString(const T& x, StringSlice params) {
            return Display<T>::ToString(x, params);
        }
    };

    struct FormatArgument {
        Ref<const void> data;
        String (*to_string)(Ref<const void> data, bool is_debug, StringSlice params);

        template<typename T>
        [[nodiscard]] static String ToString(Ref<const void> d, bool is_debug, StringSlice params) {
            const T& x = *(Ref<const T>)d;

            if (is_debug)
                return Debug<T>::ToString(x, params);
            else
                return Display<T>::ToString(x, params);
        }

        template<typename T>
        FormatArgument(const T& data) : data(NewRef(data)), to_string(&ToString<T>)
        {}
    };

    [[nodiscard]] String VFormat(const char* fmt, Slice<FormatArgument> args) {
        auto out = String::Empty();

        while (*fmt != '\0') {
            if ((*fmt == '{' || *fmt == '}') && fmt[1] == *fmt) {
                out.push(*fmt);
                fmt += 2;
            } else
            if (*fmt == '{') {
                fmt++;

                usize index = 0;
                while (*fmt >= '0' && *fmt <= '9') {
                    index = (index * 10) + (*fmt - '0');
                    fmt++;
                }

                bool is_debug = false;
                const char* params_begin = fmt;
                usize params_size = 0;

                if (*fmt == ':') {
                    fmt++;
                    if (*fmt == '?') {
                        is_debug = true;
                        fmt++;
                    }

                    params_begin = fmt;
                    while (*fmt != '}' && *fmt != '\0') {
                        params_size++;
                        fmt++;
                    }
                }

                if (*fmt == '}') {
                    if (index < args.length()) {
                        const FormatArgument& arg = args[index];

                        String formatted = arg.to_string(
                            arg.data,
                            is_debug,
                            StringSlice::New(NewSlice(params_begin, params_size))
                        );

                        out += formatted;
                    } else {
                        NACL_ASSERT(false, "Failed to format string: Index out of bounds!");
                        out += String::Of("#OOB#");
                    }
                    fmt++;
                }
            } else {
                out.push(*fmt);
                fmt++;
            }
        }
        return out;
    }

    template<typename... Args>
    [[nodiscard]] String Format(const char* fmt, const Args&... args) {
        if constexpr (sizeof...(Args) == 0) {
            return VFormat(fmt, Slice<FormatArgument>::Empty());
        } else {
            FormatArgument format_args[] = { FormatArgument(args)... };
            return VFormat(fmt, NewSlice(RefOf(format_args), sizeof...(Args)));
        }
    }

    template<typename... Args>
    void Print(const char* fmt, const Args&... args) {
        auto str = Format(fmt, args...);
        utf8::PrintChars((Slice<const ubyte>)str.chars());
    }

    template<typename... Args>
    void Println(const char* fmt, const Args&... args) {
        Print(fmt, args...);
        puts("");
    }

    template<typename T>
    [[nodiscard]] String Format1(const char* fmt, const T& arg, StringSlice params) {
        auto out = String::Empty();

        bool is_debug = params.starts_with(U'?');

        auto formatted = String::Empty();

        if (is_debug) {
            params = params.sub(1, 0);
            formatted = Debug<T>::ToString(arg, params);
        } else {
            formatted = Display<T>::ToString(arg, params);
        }

        while (*fmt != '\0') {
            if ((*fmt == '{' || *fmt == '}') && fmt[1] == *fmt) {
                out.push(*fmt);
                fmt += 2;
            } else
            if (*fmt == '{') {
                fmt++;
                out += formatted;
                if (*fmt == '}')
                    fmt++;
            } else {
                out.push(*fmt);
                fmt++;
            }
        }

        return out;
    }
} // export namespace nacl
