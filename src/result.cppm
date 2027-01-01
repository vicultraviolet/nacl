module;

#include "./macros.hpp"

export module nacl:result;

import :types;
import :unit;
import :meta;
import :concepts;
import :utils;
import :deferred;
import :ref;
import :option;

export namespace nacl {
    enum class ResultState : u8 {
        Empty, // consumed or moved from
        Ok,
        Err
    };

    template<concepts::Maker D>
    struct OkArgs {
        D deferred;
    };

    template<concepts::Maker D>
    struct ErrArgs {
        D deferred;
    };

    template<typename T, typename E>
    class Result {
    public:
        using ValueType = T;
        using ErrorType = E;
    public:
        template<typename... Args>
        [[nodiscard]] static Result Ok(Args&&... args) {
            Result out;
            ConstructAt(&out.m_Ok, Preserve<Args>(args)...);
            out.m_State = ResultState::Ok;
            return out;
        }
        template<typename F, typename... Args>
        [[nodiscard]] static Result OkWith(F&& fn, Args&&... args) {
            Result out;
            ConstructAtWith(&out.m_Ok, Preserve<F>(fn), Preserve<Args>(args)...);
            out.m_State = ResultState::Ok;
            return out;
        }
        template<concepts::Maker D>
        [[nodiscard]] static Result OkFrom(D&& deferred) {
            Result out;
            ConstructAtFrom(&out.m_Ok, Preserve<D>(deferred));
            out.m_State = ResultState::Ok;
            return out;
        }

        template<typename... Args>
        [[nodiscard]] static Result Err(Args&&... args) {
            Result out;
            ConstructAt(&out.m_Err, Preserve<Args>(args)...);
            out.m_State = ResultState::Err;
            return out;
        }
        template<typename F, typename... Args>
        [[nodiscard]] static Result ErrWith(F&& fn, Args&&... args) {
            Result out;
            ConstructAtWith(&out.m_Err, Preserve<F>(fn), Preserve<Args>(args)...);
            out.m_State = ResultState::Err;
            return out;
        }
        template<concepts::Maker D>
        [[nodiscard]] static Result ErrFrom(D&& deferred) {
            Result out;
            ConstructAtFrom(&out.m_Err, Preserve<D>(deferred));
            out.m_State = ResultState::Err;
            return out;
        }

        template<concepts::Maker D>
        Result(OkArgs<D>&& args)
        : m_State(ResultState::Empty) {
            ConstructAtFrom(&m_Ok, Preserve<D>(args.deferred));
            m_State = ResultState::Ok;
        }
        template<concepts::Maker D>
        Result(ErrArgs<D>&& args)
        : m_State(ResultState::Empty) {
            ConstructAtFrom(&m_Err, Preserve<D>(args.deferred));
            m_State = ResultState::Err;
        }

        ~Result(void) { discard(); }

        Result(const Result& other)
        : m_State(ResultState::Empty) {
            _copy_from(other);
        }
        Result& operator=(const Result& other) {
            if (this != &other) {
                discard();
                _copy_from(other);
            }
            return *this;
        }

        Result(Result&& other) noexcept
        : m_State(ResultState::Empty) {
            _move_from(other);
        }
        Result& operator=(Result&& other) noexcept {
            if (this != &other) {
                discard();
                _move_from(other);
            }
            return *this;
        }

        void discard(void) {
            if (is_ok())
                DestructAt(&m_Ok);
            else
            if (is_err())
                DestructAt(&m_Err);

            m_State = ResultState::Empty;
        }

        [[nodiscard]] constexpr bool is_ok(void) const { return m_State == ResultState::Ok; }
        [[nodiscard]] constexpr bool is_err(void) const { return m_State == ResultState::Err; }

        [[nodiscard]] constexpr T* ok_ptr(void) { return &m_Ok; }
        [[nodiscard]] constexpr const T* ok_ptr(void) const { return &m_Ok; }

        [[nodiscard]] constexpr E* err_ptr(void) { return &m_Err; }
        [[nodiscard]] constexpr const E* err_ptr(void) const { return &m_Err; }

        [[nodiscard]] T unwrap(void) && {
            NACL_VERIFY(is_ok(), "Could not unwrap Result: no ok value!");

            T out(AsRvalue(m_Ok));
            discard();
            return out;
        }
        [[nodiscard]] T expect(const char* msg) && {
            NACL_VERIFY(is_ok(), msg);

            T out(AsRvalue(m_Ok));
            discard();
            return out;
        }

        [[nodiscard]] E unwrap_err(void) && {
            NACL_VERIFY(is_err(), "Could not unwrap Result: no err value!");

            E out(AsRvalue(m_Err));
            discard();
            return out;
        }
        [[nodiscard]] E expect_err(const char* msg) && {
            NACL_VERIFY(is_err(), msg);

            E out(AsRvalue(m_Err));
            discard();
            return out;
        }

        [[nodiscard]] T unwrap_or(T x) && {
            _verify_not_empty();
            if (is_err()) {
                discard();
                return x;
            }

            T out(AsRvalue(m_Ok));
            discard();
            return out;
        }
        // `fn` receives the error, followed by `args`
        template<typename F, typename... Args>
        [[nodiscard]] T unwrap_or_with(F&& fn, Args&&... args) && {
            _verify_not_empty();
            if (is_err()) {
                T out(Preserve<F>(fn)(AsRvalue(m_Err), Preserve<Args>(args)...));
                discard();
                return out;
            }

            T out(AsRvalue(m_Ok));
            discard();
            return out;
        }

        [[nodiscard]] Option<T> ok(void) && {
            _verify_not_empty();
            auto out = is_ok()
                ? Option<T>::Some(AsRvalue(m_Ok))
                : Option<T>::None();
            discard();
            return out;
        }
        [[nodiscard]] Option<E> err(void) && {
            _verify_not_empty();
            auto out = is_err()
                ? Option<E>::Some(AsRvalue(m_Err))
                : Option<E>::None();
            discard();
            return out;
        }

        template<typename F>
        [[nodiscard]] auto map(F&& fn) && {
            using R = Result<meta::ResultOf<F, T>, E>;

            _verify_not_empty();
            auto out = is_ok()
                ? R::OkWith(Preserve<F>(fn), AsRvalue(m_Ok))
                : R::Err(AsRvalue(m_Err));
            discard();
            return out;
        }
        template<typename F>
        [[nodiscard]] auto map_err(F&& fn) && {
            using R = Result<T, meta::ResultOf<F, E>>;

            _verify_not_empty();
            auto out = is_ok()
                ? R::Ok(AsRvalue(m_Ok))
                : R::ErrWith(Preserve<F>(fn), AsRvalue(m_Err));
            discard();
            return out;
        }
        template<typename F>
        [[nodiscard]] auto and_then(F&& fn) && {
            using R = meta::ResultOf<F, T>;

            _verify_not_empty();
            auto out = is_ok()
                ? Preserve<F>(fn)(AsRvalue(m_Ok))
                : R::Err(AsRvalue(m_Err));
            discard();
            return out;
        }
        template<typename F>
        [[nodiscard]] auto or_else(F&& fn) && {
            using R = meta::ResultOf<F, E>;

            _verify_not_empty();
            auto out = is_ok()
                ? R::Ok(AsRvalue(m_Ok))
                : Preserve<F>(fn)(AsRvalue(m_Err));
            discard();
            return out;
        }

        template<typename F>
        [[nodiscard]] bool is_ok_and(F&& fn) const {
            return is_ok() && Preserve<F>(fn)(m_Ok);
        }
        template<typename F>
        [[nodiscard]] bool is_err_and(F&& fn) const {
            return is_err() && Preserve<F>(fn)(m_Err);
        }

        template<typename F>
        bool if_ok(F&& fn) {
            if (!is_ok())
                return false;

            Preserve<F>(fn)(m_Ok);
            return true;
        }
        template<typename F>
        bool if_ok(F&& fn) const {
            if (!is_ok())
                return false;

            Preserve<F>(fn)(m_Ok);
            return true;
        }
        template<typename F>
        bool if_err(F&& fn) {
            if (!is_err())
                return false;

            Preserve<F>(fn)(m_Err);
            return true;
        }
        template<typename F>
        bool if_err(F&& fn) const {
            if (!is_err())
                return false;

            Preserve<F>(fn)(m_Err);
            return true;
        }

        [[nodiscard]] Result<Ref<T>, Ref<E>> as_ref(void) {
            using R = Result<Ref<T>, Ref<E>>;

            _verify_not_empty();
            if (is_ok())
                return R::OkWith(Ref<T>::New, m_Ok);
            return R::ErrWith(Ref<E>::New, m_Err);
        }
        [[nodiscard]] Result<Ref<const T>, Ref<const E>> as_ref(void) const {
            using R = Result<Ref<const T>, Ref<const E>>;

            _verify_not_empty();
            if (is_ok())
                return R::OkWith(Ref<const T>::New, m_Ok);
            return R::ErrWith(Ref<const E>::New, m_Err);
        }

        [[nodiscard]] constexpr bool operator==(const Result& other) const
        requires concepts::EqualityComparable<T> && concepts::EqualityComparable<E> {
            if (m_State != other.m_State)
                return false;

            if (is_ok())
                return m_Ok == other.m_Ok;
            if (is_err())
                return m_Err == other.m_Err;

            return true;
        }
    private:
        Result(void) : m_State(ResultState::Empty) {}

        void _verify_not_empty(void) const {
            NACL_VERIFY(m_State != ResultState::Empty, "Result was already consumed!");
        }

        // both expect `this` to be empty
        void _copy_from(const Result& other) {
            if (other.is_ok())
                ConstructAt(&m_Ok, other.m_Ok);
            else
            if (other.is_err())
                ConstructAt(&m_Err, other.m_Err);

            m_State = other.m_State;
        }
        void _move_from(Result& other) {
            if (other.is_ok())
                ConstructAt(&m_Ok, AsRvalue(other.m_Ok));
            else
            if (other.is_err())
                ConstructAt(&m_Err, AsRvalue(other.m_Err));

            m_State = other.m_State;
            other.discard();
        }
    private:
        union {
            T m_Ok;
            E m_Err;
        };
        ResultState m_State;
    };

    template<typename D>
    [[nodiscard]] constexpr auto OkFrom(D&& deferred) {
        return OkArgs<D>{ Preserve<D>(deferred) };
    }
    template<typename T, typename... Args>
    [[nodiscard]] auto MakeOk(Args&&... args) {
        return OkFrom(NewDeferredConstruct<T>(Preserve<Args>(args)...));
    }
    template<typename F, typename... Args>
    [[nodiscard]] auto OkWith(F&& fn, Args&&... args) {
        return OkFrom(NewDeferredCall(Preserve<F>(fn), Preserve<Args>(args)...));
    }
    template<typename T>
    [[nodiscard]] auto Ok(T&& x) {
        using NoRef = meta::RemoveConst<meta::RemoveReference<T>>;
        return MakeOk<NoRef>(Preserve<T>(x));
    }
    [[nodiscard]] inline auto Ok(void) { return MakeOk<Unit>(); }

    template<typename D>
    [[nodiscard]] constexpr auto ErrFrom(D&& deferred) {
        return ErrArgs<D>{ Preserve<D>(deferred) };
    }
    template<typename E, typename... Args>
    [[nodiscard]] auto MakeErr(Args&&... args) {
        return ErrFrom(NewDeferredConstruct<E>(Preserve<Args>(args)...));
    }
    template<typename F, typename... Args>
    [[nodiscard]] auto ErrWith(F&& fn, Args&&... args) {
        return ErrFrom(NewDeferredCall(Preserve<F>(fn), Preserve<Args>(args)...));
    }
    template<typename E>
    [[nodiscard]] auto Err(E&& x) {
        using NoRef = meta::RemoveConst<meta::RemoveReference<E>>;
        return MakeErr<NoRef>(Preserve<E>(x));
    }

    template<typename T, typename E>
    [[nodiscard]] auto OkOr(Option<T>&& option, E&& err) {
        using NoRef = meta::RemoveConst<meta::RemoveReference<E>>;
        using R = Result<T, NoRef>;

        if (option.is_none())
            return R::Err(Preserve<E>(err));
        return R::Ok(AsRvalue(option).unwrap());
    }
    template<typename T, typename F, typename... Args>
    [[nodiscard]] auto OkOrWith(Option<T>&& option, F&& fn, Args&&... args) {
        using R = Result<T, meta::ResultOf<F, Args...>>;

        if (option.is_none())
            return R::ErrWith(Preserve<F>(fn), Preserve<Args>(args)...);
        return R::Ok(AsRvalue(option).unwrap());
    }
} // export namespace nacl
