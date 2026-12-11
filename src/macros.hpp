#ifndef NACL_MACROS_HPP
#define NACL_MACROS_HPP

#if defined(__has_cpp_attribute) && __has_cpp_attribute(msvc::no_unique_address)
    #define NACL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#elif defined(__has_cpp_attribute) && __has_cpp_attribute(no_unique_address)
    #define NACL_NO_UNIQUE_ADDRESS [[no_unique_address]]
#else
    #define NACL_NO_UNIQUE_ADDRESS
#endif

#define NACL_PANIC(msg) throw msg

#define NACL_VERIFY(x, err) do { if (!(x)) NACL_PANIC(err); } while (0)

#ifndef NACL_CONFIG_DISTRIBUTION
    #define NACL_ASSERT(x, err) NACL_VERIFY(x, err)
#else
    #define NACL_ASSERT(x, err)
#endif

#endif // NACL_MACROS_HPP
