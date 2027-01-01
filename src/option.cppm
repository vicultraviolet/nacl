module;

#include "./macros.hpp"

export module nacl:option;

import :types;
import :tags;
import :unit;
import :meta;
import :concepts;
import :niche;
import :utils;
import :ref;

export namespace nacl {
    template<typename T>
    class NicheStorage {
        using Traits = NicheTraits<T>;
    public:
        constexpr NicheStorage(void)
        : m_Value(Traits::None())
        {}

        template<typename... Args>
        constexpr NicheStorage(tags::InPlace, Args&&... args)
        : m_Value(Preserve<Args>(args)...) {
            NACL_ASSERT(Traits::IsSome(m_Value),
                "Some() was given the niche 'none' value!"
            );
        }
        template<typename F, typename... Args>
        constexpr NicheStorage(tags::InPlaceWith, F&& fn, Args&&... args)
        : m_Value(Preserve<F>(fn)(Preserve<Args>(args)...)) {
            NACL_ASSERT(Traits::IsSome(m_Value),
                "Some() was given the niche 'none' value!"
            );
        }
        template<concepts::Maker D>
        constexpr NicheStorage(tags::InPlaceFrom, D&& deferred)
        : m_Value(Preserve<D>(deferred).make()) {
            NACL_ASSERT(Traits::IsSome(m_Value),
                "Some() was given the niche 'none' value!"
            );
        }

        constexpr ~NicheStorage(void) {
            DestructAt(&m_Value);
        }

        void reset(void) { m_Value = Traits::None(); }

        constexpr NicheStorage(const NicheStorage& other)
        : m_Value(other.m_Value)
        {}
        constexpr NicheStorage& operator=(const NicheStorage& other) {
            m_Value = other.m_Value;
            return *this;
        }

        NicheStorage(NicheStorage&& other) noexcept
        : m_Value(AsRvalue(other.m_Value)) {
            other.reset();
        }
        NicheStorage& operator=(NicheStorage&& other) noexcept {
            if (this != &other) {
                m_Value = AsRvalue(other.m_Value);
                other.reset();
            }
            return *this;
        }

        [[nodiscard]] constexpr bool has_value(void) const { return Traits::IsSome(m_Value); }

        [[nodiscard]] constexpr T* ptr(void) { return &m_Value; }
        [[nodiscard]] constexpr const T* ptr(void) const { return &m_Value; }
    private:
        union { T m_Value; };
    };

    template<typename T>
    class FlagStorage {
    public:
        constexpr FlagStorage(void)
        : m_IsSome(false)
        {}

        template<typename... Args>
        constexpr FlagStorage(tags::InPlace, Args&&... args)
        : m_Value(Preserve<Args>(args)...), m_IsSome(true)
        {}
        template<typename F, typename... Args>
        constexpr FlagStorage(tags::InPlaceWith, F&& fn, Args&&... args)
        : m_Value(Preserve<F>(fn)(Preserve<Args>(args)...)), m_IsSome(true)
        {}
        template<concepts::Maker D>
        constexpr FlagStorage(tags::InPlaceFrom, D&& deferred)
        : m_Value(Preserve<D>(deferred).make()), m_IsSome(true) {}

        void reset(void) {
            if (m_IsSome) {
                DestructAt(&m_Value);
                m_IsSome = false;
            }
        }

        constexpr ~FlagStorage(void) { reset(); }

        constexpr FlagStorage(const FlagStorage& other)
        : m_IsSome(false) {
            if (other.m_IsSome) {
                ConstructAt(&m_Value, other.m_Value);
                m_IsSome = true;
            }
        }
        constexpr FlagStorage& operator=(const FlagStorage& other) {
            if (this == &other)
                return *this;

            if (!other.m_IsSome) {
                reset();
            } else
            if (m_IsSome) {
                m_Value = other.m_Value;
            } else {
                ConstructAt(&m_Value, other.m_Value);
                m_IsSome = true;
            }

            return *this;
        }

        FlagStorage(FlagStorage&& other) noexcept
        : m_IsSome(false) {
            if (other.m_IsSome) {
                ConstructAt(&m_Value, AsRvalue(other.m_Value));
                m_IsSome = true;
                other.reset();
            }
        }
        FlagStorage& operator=(FlagStorage&& other) noexcept {
            if (this == &other)
                return *this;

            if (!other.m_IsSome) {
                reset();
            } else
            if (m_IsSome) {
                m_Value = AsRvalue(other.m_Value);
            } else {
                ConstructAt(&m_Value, AsRvalue(other.m_Value));
                m_IsSome = true;
            }
            other.reset();

            return *this;
        }

        [[nodiscard]] constexpr bool has_value(void) const { return m_IsSome; }

        [[nodiscard]] constexpr T* ptr(void) { return &m_Value; }
        [[nodiscard]] constexpr const T* ptr(void) const { return &m_Value; }
    private:
        union { T m_Value; };
        bool m_IsSome;
    };

    template<typename T>
    using OptionStorage = meta::Conditional<
        concepts::HasNiche<T>,
        NicheStorage<T>,
        FlagStorage<T>
    >;

    template<typename T>
    class Option {
    public:
        using ValueType = T;
    public:
        template<typename... Args>
        [[nodiscard]] static constexpr Option Some(Args&&... args) {
            return Option(tags::InPlace{}, Preserve<Args>(args)...);
        }
        template<typename F, typename... Args>
        [[nodiscard]] static constexpr Option SomeWith(F&& fn, Args&&... args) {
            return Option(tags::InPlaceWith{}, Preserve<F>(fn), Preserve<Args>(args)...);
        }
        template<concepts::Maker D>
        [[nodiscard]] static constexpr Option SomeFrom(D&& deferred) {
            return Option(tags::InPlaceFrom{}, Preserve<D>(deferred));
        }

        [[nodiscard]] static constexpr Option None(void) { return Option(); }

        void discard(void) {
            m_Storage.reset();
        }

        constexpr Option(Unit) {}
        Option& operator=(Unit) {
            discard();
            return *this;
        }

        [[nodiscard]] constexpr bool is_some(void) const { return m_Storage.has_value(); }
        [[nodiscard]] constexpr bool is_none(void) const { return !is_some(); }

        [[nodiscard]] constexpr T* ptr(void) { return m_Storage.ptr(); }
        [[nodiscard]] constexpr const T* ptr(void) const { return m_Storage.ptr(); }

        [[nodiscard]] T unwrap(void) && {
            NACL_VERIFY(is_some(), "Could not unwrap Option: no value!");

            T out(AsRvalue(*ptr()));
            discard();
            return out;
        }
        [[nodiscard]] T expect(const char* msg) && {
            NACL_VERIFY(is_some(), msg);

            T out(AsRvalue(*ptr()));
            discard();
            return out;
        }
        [[nodiscard]] T unwrap_or(T x) && {
            if (is_none())
                return x;

            T out(AsRvalue(*ptr()));
            discard();
            return out;
        }
        template<typename F, typename... Args>
        [[nodiscard]] T unwrap_or_with(F&& fn, Args&&... args) && {
            if (is_none())
                return Preserve<F>(fn)(Preserve<Args>(args)...);

            T out(AsRvalue(*ptr()));
            discard();
            return out;
        }

        template<typename F>
        [[nodiscard]] auto map(F&& fn) && {
            using U = meta::ResultOf<F, T>;

            if (is_none())
                return Option<U>::None();

            auto out = Option<U>::SomeWith(Preserve<F>(fn), AsRvalue(*ptr()));
            discard();
            return out;
        }
        template<typename F>
        [[nodiscard]] auto and_then(F&& fn) && {
            using R = meta::ResultOf<F, T>;

            if (is_none())
                return R::None();

            auto out = Preserve<F>(fn)(AsRvalue(*ptr()));
            discard();
            return out;
        }
        template<typename F>
        [[nodiscard]] Option or_else(F&& fn) && {
            if (is_some())
                return AsRvalue(*this);
            return Preserve<F>(fn)();
        }

        template<typename F>
        [[nodiscard]] bool is_some_and(F&& fn) const {
            return is_some() && Preserve<F>(fn)(*ptr());
        }
        template<typename F>
        [[nodiscard]] Option filter(F&& fn) && {
            if (is_some_and(Preserve<F>(fn)))
                return AsRvalue(*this);

            discard();
            return Option::None();
        }

        template<typename F>
        bool if_some(F&& fn) {
            if (is_none())
                return false;

            Preserve<F>(fn)(*ptr());
            return true;
        }
        template<typename F>
        bool if_some(F&& fn) const {
            if (is_none())
                return false;

            Preserve<F>(fn)(*ptr());
            return true;
        }

        [[nodiscard]] Option<Ref<T>> as_ref(void) {
            if (is_none())
                return Option<Ref<T>>::None();
            return Option<Ref<T>>::SomeWith(Ref<T>::New, *ptr());
        }
        [[nodiscard]] Option<Ref<const T>> as_ref(void) const {
            if (is_none())
                return Option<Ref<const T>>::None();
            return Option<Ref<const T>>::SomeWith(Ref<const T>::New, *ptr());
        }

        [[nodiscard]] constexpr bool operator==(Unit) const { return is_none(); }

        [[nodiscard]] constexpr bool operator==(const Option& other) const
        requires concepts::EqualityComparable<T> {
            if (is_some() != other.is_some())
                return false;

            return is_none() || *ptr() == *other.ptr();
        }
    private:
        constexpr Option(void) = default;

        template<typename... Args>
        constexpr Option(tags::InPlace, Args&&... args)
        : m_Storage(tags::InPlace{}, Preserve<Args>(args)...)
        {}

        template<typename F, typename... Args>
        constexpr Option(tags::InPlaceWith, F&& fn, Args&&... args)
        : m_Storage(tags::InPlaceWith{}, Preserve<F>(fn), Preserve<Args>(args)...)
        {}

        template<concepts::Maker D>
        constexpr Option(tags::InPlaceFrom, D&& deferred)
        : m_Storage(tags::InPlaceFrom{}, Preserve<D>(deferred))
        {}
    private:
        OptionStorage<T> m_Storage;
    };

    template<typename T>
    [[nodiscard]] constexpr auto Some(T&& x) {
        using NoRef = meta::RemoveConst<meta::RemoveReference<T>>;
        return Option<NoRef>::Some(Preserve<T>(x));
    }

    template<typename T, typename... Args>
    [[nodiscard]] constexpr Option<T> MakeSome(Args&&... args) {
        return Option<T>::Some(Preserve<Args>(args)...);
    }

    template<typename F, typename... Args>
    [[nodiscard]] constexpr auto SomeWith(F&& fn, Args&&... args) {
        using T = meta::ResultOf<F, Args...>;
        return Option<T>::SomeWith(
            Preserve<F>(fn),
            Preserve<Args>(args)...
        );
    }
    template<concepts::Maker D>
    [[nodiscard]] constexpr auto SomeFrom(D&& deferred) {
        using T = typename meta::RemoveReference<D>::ResultOf;
        return Option<T>::SomeFrom(Preserve<D>(deferred));
    }

    template<typename T>
    [[nodiscard]] constexpr Option<T> None(void) { return Option<T>::None(); }

    [[nodiscard]] constexpr Unit None(void) { return Unit{}; }

    template<typename T>
    [[nodiscard]] Option<Ref<T>> OptionRefOf(T* ptr) {
        if (ptr)
            return SomeWith(Ref<T>::Of, ptr);
        else
            return None();
    }
} // export namespace nacl
