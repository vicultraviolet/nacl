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
} // export namespace nacl
