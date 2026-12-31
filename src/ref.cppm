module;

#include "./macros.hpp"

export module nacl:ref;

import :types;
import :meta;
import :concepts;
import :niche;
import :utils;

export namespace nacl {
    template<typename T>
    class Ref {
    public:
        using ValueType = T;
    public:
        [[nodiscard]] static constexpr Ref New(T& referenced) {
            return Ref(&referenced);
        }

        [[nodiscard]] static constexpr Ref Of(T* data) {
            NACL_ASSERT(data, "Failed to create Ref from ptr: Null ptr!");
            return Ref(data);
        }

        Ref(const Ref& other) = default;
        Ref& operator=(const Ref& other) = default;

        [[nodiscard]] constexpr T* ptr(void) const { return m_Data; }
		[[nodiscard]] constexpr T& operator*(void) const {
    		NACL_ASSERT(m_Data, "Failed to dereference Ref: Null ptr!");
    		return *m_Data;
		}
		[[nodiscard]] constexpr T* operator->(void) const {
    		NACL_ASSERT(m_Data, "Failed to dereference Ref: Null ptr!");
    		return m_Data;
		}

		[[nodiscard]] constexpr bool operator==(Ref other) const {
    		return m_Data == other.m_Data;
		}
		[[nodiscard]] constexpr bool operator!=(Ref other) const { return m_Data != other.m_Data; }

		template<typename U> requires meta::IsConvertible<T*, U*>
		[[nodiscard]] operator Ref<U>(void) const {
    		return Ref<U>(As<U*>(m_Data));
		}

		template<typename U>
		[[nodiscard]] explicit operator Ref<U>(void) const {
    		return Ref<U>(Transmute<U*>(m_Data));
		}
    private:
        constexpr Ref(T* data) : m_Data(data) {}

        template<typename U>
        friend class Ref;

        friend struct NicheTraits<Ref<T>>;
    private:
        T* m_Data;
    };

    template<concepts::Void T>
    class Ref<T> {
    public:
        using ValueType = T;
    public:
        [[nodiscard]] static constexpr Ref Of(T* data) {
            NACL_ASSERT(data, "Failed to create Ref from ptr: Null ptr!");
            return Ref(data);
        }

        Ref(const Ref& other) = default;
        Ref& operator=(const Ref& other) = default;

        [[nodiscard]] constexpr T* ptr(void) const { return m_Data; }

		[[nodiscard]] constexpr bool operator==(Ref other) const {
    		return m_Data == other.m_Data;
		}
		[[nodiscard]] constexpr bool operator!=(Ref other) const { return m_Data != other.m_Data; }

		template<typename U> requires meta::IsConvertible<T*, U*>
		[[nodiscard]] operator Ref<U>(void) const {
    		return Ref<U>(As<U*>(m_Data));
		}

		template<typename U>
		[[nodiscard]] explicit operator Ref<U>(void) const {
    		return Ref<U>(Transmute<U*>(m_Data));
		}
    private:
        constexpr Ref(T* data) : m_Data(data) {}

        template<typename U>
        friend class Ref;

        friend struct NicheTraits<Ref<T>>;
    private:
        T* m_Data;
    };

    template<typename T>
    struct NicheTraits<Ref<T>> {
        static constexpr Ref<T> None(void) { return Ref<T>(nullptr); }
        static constexpr bool IsSome(Ref<T> x) { return x.ptr() != nullptr; }
    };

    template<typename T>
    [[nodiscard]] Ref<T> NewRef(T& referenced) { return Ref<T>::New(referenced); }

    template<typename T>
    [[nodiscard]] Ref<T> RefOf(T* ptr) { return Ref<T>::Of(ptr); }
} // export namespace nacl
