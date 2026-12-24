#pragma once

/// @brief CRTP singleton base. Derive as `class Foo : public util::ISingleton<Foo>` and add
/// `explicit Foo(Access a) : ISingleton<Foo>(a) {}`.
template <typename Derived>
class ISingleton {
protected:
    struct Access {
        constexpr Access()= default;
    };

public:
    ISingleton(const ISingleton &)            = delete;
    ISingleton(ISingleton &&)                 = delete;
    ISingleton &operator= (const ISingleton &)= delete;
    ISingleton &operator= (ISingleton &&)     = delete;

public:
    static Derived &Instance()
    {
        static Derived s_inst { Access {} };
        return s_inst;
    }

protected:
    explicit ISingleton(Access /*unused*/) { }

    ~ISingleton()= default; // Non-virtual: CRTP singletons are not deleted through ISingleton*.
};
