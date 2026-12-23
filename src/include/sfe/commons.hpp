#pragma once
#include<cppp/int.hpp>
namespace sfe{
    using namespace cppp::literals;
    #ifdef __INTELLISENSE__
    #define SFE_ANNOT(t)
    #else
    // GCC please stop doing this to me
    // https://gcc.gnu.org/bugzilla/show_bug.cgi?id=127427
    #define SFE_ANNOT(t) [[=^^std::type_identity_t<t>]]
    #endif
}
