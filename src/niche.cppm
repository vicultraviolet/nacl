export module nacl:niche;

import :concepts;

export namespace nacl {
    template<typename T>
    struct NicheTraits {};

    namespace concepts {
        template<typename T>
        concept HasNiche = requires(const T& x) {
            { NicheTraits<T>::None() } -> Same<T>;
            { NicheTraits<T>::IsSome(x) } -> Same<bool>;
        };
    } // namespace concepts

    template<typename T>
    struct NicheTraits<T*> {
        static constexpr T* None(void) { return nullptr; }
        static constexpr bool IsSome(T* x) { return x != nullptr; }
    };
} // export namespace nacl
