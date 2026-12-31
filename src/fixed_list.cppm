export module nacl:fixed_list;

import :types;
import :meta;
import :concepts;
import :utils;
import :ref;
import :array_iterators;

export namespace nacl {
    template<typename T, usize L>
    class FixedList {
    public:
        using ValueType = T;

        using Iterator = ArrayIterator<FixedList>;
        using ConstIterator = ArrayConstIterator<FixedList>;
        using ReverseIterator = ArrayReverseIterator<FixedList>;
        using ConstReverseIterator = ArrayConstReverseIterator<FixedList>;
    public:
        template<typename... Elements>
        [[nodiscard]] static FixedList New(Elements&&... elements) {
            static_assert(sizeof...(Elements) == L);

            FixedList list;

            usize i = 0;
            ((void)[&](void) {
                ConstructAt(list.ptr() + i, Preserve<Elements>(elements));
                i++;
            }(), ...);

            return list;
        }

        template<concepts::Maker... D>
        [[nodiscard]] static FixedList Make(D&&... deferreds) {
            static_assert(sizeof...(D) == L);

            FixedList list;

            usize i = 0;
            ((void)[&](void) {
                ConstructAtFrom(list.ptr() + i, Preserve<D>(deferreds));
                i++;
            }(), ...);

            return list;
        }

        template<typename... Args>
        [[nodiscard]] static FixedList Fill(const Args&... args) {
            FixedList list;

            for (usize i = 0; i < L; i++)
                ConstructAt(list.ptr() + i, args...);

            return list;
        }
        template<typename F, typename... Args>
        [[nodiscard]] static FixedList FillWith(const F& fn, const Args&... args) {
            FixedList list;

            for (usize i = 0; i < L; i++)
                ConstructAtWith(list.ptr() + i, fn, args...);

            return list;
        }
        template<concepts::Maker D>
        [[nodiscard]] static FixedList FillFrom(usize length, const D& deferred) {
            FixedList list;

            for (usize i = 0; i < L; i++)
                ConstructAtFrom(list.ptr() + i, deferred);

            return list;
        }

        ~FixedList(void) {
            for (auto it = rbegin(); it != rend(); it++)
                it->~T();
        }

        FixedList(const FixedList& other)
        : FixedList() {
            for (usize i = 0; i < L; i++)
                ConstructAt(ptr() + i, other[i]);
        }
        FixedList& operator=(const FixedList& other) {
            if (this != &other) {
                for (usize i = 0; i < L; i++)
                    ptr()[i] = other[i];
            }
            return *this;
        }

        FixedList(FixedList&& other)
        : FixedList() {
            for (usize i = 0; i < L; i++)
                ConstructAt(ptr() + i, AsRvalue(other[i]));
        }

        FixedList& operator=(FixedList&& other) {
            if (this != &other) {
                for (usize i = 0; i < L; i++)
                    ptr()[i] = AsRvalue(other[i]);
            }
            return *this;
        }

        [[nodiscard]] constexpr auto at(usize i) {
            return Iterator::New(ptr() + i);
        }
        [[nodiscard]] constexpr auto at(usize i) const {
            return ConstIterator::New(ptr() + i);
        }
        [[nodiscard]] constexpr auto rat(usize i) {
            return at(L).reverse() + 1 + i;
        }
        [[nodiscard]] constexpr auto rat(usize i) const {
            return at(L).reverse() + 1 + i;
        }

        [[nodiscard]] constexpr auto begin(void) { return at(0); }
        [[nodiscard]] constexpr auto end(void) { return at(L); }

        [[nodiscard]] constexpr auto begin(void) const { return at(0); }
        [[nodiscard]] constexpr auto end(void) const { return at(L); }

        [[nodiscard]] constexpr auto rbegin(void) { return rat(0); }
        [[nodiscard]] constexpr auto rend(void) { return rat(L); }

        [[nodiscard]] constexpr auto rbegin(void) const { return rat(0); }
        [[nodiscard]] constexpr auto rend(void) const { return rat(L); }

        [[nodiscard]] constexpr T& operator[](usize i) { return ptr()[i]; }
        [[nodiscard]] constexpr const T& operator[](usize i) const { return ptr()[i]; }

        [[nodiscard]] constexpr Ref<T> ref(void) { return RefOf(ptr()); }
        [[nodiscard]] constexpr Ref<const T> ref(void) const { return RefOf(ptr()); }

        [[nodiscard]] constexpr T* ptr(void) { return Transmute<T*>(m_Data); }
        [[nodiscard]] constexpr const T* ptr(void) const { return Transmute<const T*>(m_Data); }

        [[nodiscard]] static constexpr usize Length(void) { return L; }
        [[nodiscard]] constexpr usize length(void) const { return L; }
        [[nodiscard]] constexpr usize capacity(void) const { return L; }
    private:
        FixedList(void) = default;
    private:
        alignas(T) ubyte m_Data[sizeof(T) * L];
    };

    template<typename Head, typename... Tail>
    [[nodiscard]] auto NewFixedList(Head&& head, Tail&&... tail) {
        using T = meta::RemoveReference<Head>;
        constexpr usize k_Length = sizeof...(Tail) + 1;
        return FixedList<T, k_Length>::New(
            Preserve<Head>(head),
            Preserve<Tail>(tail)...
        );
    }

    template<concepts::Maker HeadDeferred, concepts::Maker... TailDeferred>
    [[nodiscard]] auto MakeFixedList(
        HeadDeferred&& head_deferred,
        TailDeferred&&... tail_deferred
    ) {
        using T = typename HeadDeferred::ResultOf;
        constexpr usize k_Length = sizeof...(TailDeferred) + 1;
        return FixedList<T, k_Length>::Make(
            Preserve<HeadDeferred>(head_deferred),
            Preserve<TailDeferred>(tail_deferred)...
        );
    }
} // export namespace nacl
