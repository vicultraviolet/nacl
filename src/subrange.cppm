export module nacl:subrange;

import :types;
import :meta;
import :concepts;
import :niche;
import :utils;
import :option;

export namespace nacl {
    template<concepts::RandomAccessIterator It>
    [[nodiscard]] constexpr isize Distance(It first, It last) {
        return last - first;
    }

    template<concepts::InputIterator It>
    [[nodiscard]] constexpr isize Distance(It first, It last) {
        isize count = 0;
        while (first != last) {
            first++;
            count++;
        }
        return count;
    }

    template<concepts::InputIterator It>
    class Subrange {
    public:
        using ValueType = It::ValueType;
        using Iterator = It;
    public:
        [[nodiscard]] static constexpr Subrange New(It&& begin, It&& end) {
            return Subrange(Preserve<It>(begin), Preserve<It>(end));
        }

        template<typename Container>
        [[nodiscard]] static constexpr Subrange Of(Container& c) {
            static_assert(concepts::Same<It, decltype(c.begin())>);
            return Subrange(c.begin(), c.end());
        }
        template<typename Container>
        [[nodiscard]] static constexpr Subrange Of(const Container& c) {
            static_assert(concepts::Same<It, decltype(c.begin())>);
            return Subrange(c.begin(), c.end());
        }

        [[nodiscard]] constexpr auto reverse(void) const
        requires concepts::BidirectionalIterator<It> {
            return Subrange<typename It::Reversed>::New(m_End.reverse() + 1, m_Begin.reverse() + 1);
        }

        [[nodiscard]] constexpr bool starts_with(Subrange<It> match) {
            if (match.length() > length())
                return false;

            auto it1 = match.begin();
            auto it2 = begin();
            while (it1 != match.end()) {
                if (*it1 != *it2)
                    return false;

                it1++;
                it2++;
            }

            return true;
        }

        [[nodiscard]] constexpr Option<It> find(Subrange<It> needle) {
            for (auto start = m_Begin; start != m_End; start++) {
                auto it1 = start;
                auto it2 = needle.m_Begin;

                while (it2 != needle.m_End && it1 != m_End && *it1 == *it2) {
                    it1++;
                    it2++;
                }

                if (it2 == needle.m_End)
                    return Some(start);
            }

            return None();
        }
        [[nodiscard]] constexpr bool contains(Subrange<It> needle) {
            return find(needle).is_some();
        }

        [[nodiscard]] constexpr Iterator at(usize i) const { return m_Begin + i; }
        [[nodiscard]] constexpr Iterator begin(void) const { return m_Begin; }
        [[nodiscard]] constexpr Iterator end(void) const { return m_End; }

        [[nodiscard]] constexpr isize distance(void) const { return Distance(m_Begin, m_End); }
        [[nodiscard]] constexpr usize length(void) const { return (usize)Absolute(distance()); }
        [[nodiscard]] constexpr bool is_empty(void) const { return length() == 0; }

  		template<typename It2>
	    requires concepts::Convertible<It, It2>
		[[nodiscard]] operator Subrange<It2>(void) const {
    		return Subrange<It2>::New(m_Begin, m_End);
		}
    private:
        constexpr Subrange(It&& begin, It&& end)
        : m_Begin(Preserve<It>(begin)),
          m_End(Preserve<It>(end))
        {}

        friend struct NicheTraits<Subrange<It>>;
    private:
        It m_Begin, m_End;
    };

    template<concepts::InputIterator It>
    struct NicheTraits<Subrange<It>> {
        static constexpr Subrange<It> None(void) {
            return Subrange<It>(
                NicheTraits<It>::None(),
                NicheTraits<It>::None()
            );
        }
        static constexpr bool IsSome(Subrange<It> x) {
            return NicheTraits<It>::IsSome(x.m_Begin) &&
                   NicheTraits<It>::IsSome(x.m_End);
        }
    };

    template<typename It>
    [[nodiscard]] constexpr auto NewSubrange(It&& begin, It&& end) {
        using IterType = meta::RemoveConst<meta::RemoveReference<It>>;
        return Subrange<IterType>::New(
            Preserve<IterType>(begin),
            Preserve<IterType>(end)
        );
    }

    template<typename T>
    [[nodiscard]] constexpr auto SubrangeOf(T& container) {
        using It = decltype(container.begin());
        return Subrange<It>::Of(container);
    }
    template<typename T>
    [[nodiscard]] constexpr auto SubrangeOf(const T& container) {
        using It = decltype(container.begin());
        return Subrange<It>::Of(container);
    }
    template<typename T>
    [[nodiscard]] constexpr auto ConstSubrangeOf(const T& container) {
        return SubrangeOf(container);
    }
} // namespace nacl
