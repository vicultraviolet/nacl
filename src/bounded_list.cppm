export module nacl:bounded_list;

import :types;
import :meta;
import :concepts;
import :utils;
import :ref;
import :array_iterators;

export namespace nacl {
    template<typename T, usize C>
    class BoundedList {
    public:
        using ValueType = T;

        using Iterator = ArrayIterator<BoundedList>;
        using ConstIterator = ArrayConstIterator<BoundedList>;
        using ReverseIterator = ArrayReverseIterator<BoundedList>;
        using ConstReverseIterator = ArrayConstReverseIterator<BoundedList>;
    public:
        [[nodiscard]] static BoundedList Empty(void) { return BoundedList(); }
        [[nodiscard]] static BoundedList Default(void) { return Empty(); }

        template<typename... Elements>
        [[nodiscard]] static BoundedList New(Elements&&... elements) {
            BoundedList list;
            ((void)[&](void) {
                list.add_to_back(Preserve<Elements>(elements));
            }(), ...);
            return list;
        }

        template<concepts::Maker... D>
        [[nodiscard]] static BoundedList Make(D&&... deferreds) {
            BoundedList list;
            ((void)[&](void) {
                list.add_to_back_from(Preserve<D>(deferreds));
            }(), ...);
            return list;
        }

        template<typename... Args>
        [[nodiscard]] static BoundedList Fill(usize length, const Args&... args) {
            BoundedList list;
            while (list.m_Length != length)
                list.add_to_back(args...);
            return list;
        }
        template<typename F, typename... Args>
        [[nodiscard]] static BoundedList FillWith(usize length, const F& fn, const Args&... args) {
            BoundedList list;
            while (list.m_Length != length)
                list.add_to_back_with(fn, args...);
            return list;
        }
        template<concepts::Maker D>
        [[nodiscard]] static BoundedList FillFrom(usize length, const D& deferred) {
            BoundedList list;
            while (list.m_Length != length)
                list.add_to_back_from(deferred);
            return list;
        }

        constexpr ~BoundedList(void) { clear(); }

        BoundedList(const BoundedList& other)
        : BoundedList() {
            while (m_Length != other.m_Length)
                add_to_back(other[m_Length]);
        }
        BoundedList& operator=(const BoundedList& other) {
            if (this != &other) {
                if (m_Length == other.m_Length) {
                    for (usize i = 0; i < m_Length; i++) {
                        ptr()[i] = other[i];
                    }
                } else {
                    clear();
                    while (m_Length != other.m_Length)
                        add_to_back(other[m_Length]);
                }
            }
            return *this;
        }

        BoundedList(BoundedList&& other)
        : BoundedList() {
            while (m_Length != other.m_Length)
                add_to_back(AsRvalue(other[m_Length]));
        }
        BoundedList& operator=(BoundedList&& other) {
            if (this != &other) {
                if (m_Length == other.m_Length) {
                    for (usize i = 0; i < m_Length; i++) {
                        ptr()[i] = AsRvalue(other[i]);
                    }
                } else {
                    clear();
                    while (m_Length != other.m_Length)
                        add_to_back(AsRvalue(other[m_Length]));
                }
            }
            return *this;
        }

        template<typename... Args>
        usize add_to_back(Args&&... args) {
            ConstructAt(ptr() + m_Length, Preserve<Args>(args)...);
            return m_Length++;
        }
        template<typename F, typename... Args>
        usize add_to_back_with(F&& fn, Args&&... args) {
            ConstructAtWith(ptr() + m_Length, Preserve<F>(fn), Preserve<Args>(args)...);
            return m_Length++;
        }
        template<concepts::Maker D>
        usize add_to_back_from(D&& deferred) {
            ConstructAtFrom(ptr() + m_Length, Preserve<D>(deferred));
            return m_Length++;
        }

        void remove_from_back(void) {
            DestructAt(ptr() + m_Length - 1);
            m_Length--;
        }

        constexpr void clear(void) {
            for (auto it = rbegin(); it != rend(); it++)
                it->~T();

            m_Length = 0;
        }

        [[nodiscard]] constexpr auto at(usize i) {
            return Iterator::New(ptr() + i);
        }
        [[nodiscard]] constexpr auto at(usize i) const {
            return ConstIterator::New(ptr() + i);
        }
        [[nodiscard]] constexpr auto rat(usize i) {
            return at(m_Length).reverse() + 1 + i;
        }
        [[nodiscard]] constexpr auto rat(usize i) const {
            return at(m_Length).reverse() + 1 + i;
        }

        [[nodiscard]] constexpr auto begin(void) { return at(0); }
        [[nodiscard]] constexpr auto end(void) { return at(m_Length); }

        [[nodiscard]] constexpr auto begin(void) const { return at(0); }
        [[nodiscard]] constexpr auto end(void) const { return at(m_Length); }

        [[nodiscard]] constexpr auto rbegin(void) { return rat(0); }
        [[nodiscard]] constexpr auto rend(void) { return rat(m_Length); }

        [[nodiscard]] constexpr auto rbegin(void) const { return rat(0); }
        [[nodiscard]] constexpr auto rend(void) const { return rat(m_Length); }

        [[nodiscard]] constexpr T& operator[](usize i) { return ptr()[i]; }
        [[nodiscard]] constexpr const T& operator[](usize i) const { return ptr()[i]; }

        [[nodiscard]] constexpr Ref<T> ref(void) { return RefOf(ptr()); }
        [[nodiscard]] constexpr Ref<const T> ref(void) const { return RefOf(ptr()); }

        [[nodiscard]] constexpr T* ptr(void) { return Transmute<T*>(m_Data); }
        [[nodiscard]] constexpr const T* ptr(void) const { return Transmute<const T*>(m_Data); }

        [[nodiscard]] constexpr usize length(void) const { return m_Length; }

        [[nodiscard]] constexpr usize capacity(void) const { return C; }
        [[nodiscard]] static constexpr usize Capacity(void) { return C; }
    private:
        BoundedList(void) = default;
    private:
        alignas(T) ubyte m_Data[sizeof(T) * C];
        usize m_Length = 0;
    };

    template<typename Head, typename... Tail>
        [[nodiscard]] auto NewBoundedList(Head&& head, Tail&&... tail) {
            using T = meta::RemoveReference<Head>;
            constexpr usize k_Length = sizeof...(Tail) + 1;
            return BoundedList<T, k_Length>::New(
                Preserve<Head>(head),
                Preserve<Tail>(tail)...
            );
        }

        template<concepts::Maker HeadDeferred, concepts::Maker... TailDeferred>
        [[nodiscard]] auto MakeBoundedList(
            HeadDeferred&& head_deferred,
            TailDeferred&&... tail_deferred
        ) {
            using T = typename HeadDeferred::ResultOf;
            constexpr usize k_Length = sizeof...(TailDeferred) + 1;
            return BoundedList<T, k_Length>::Make(
                Preserve<HeadDeferred>(head_deferred),
                Preserve<TailDeferred>(tail_deferred)...
            );
        }
} // export namespace nacl
