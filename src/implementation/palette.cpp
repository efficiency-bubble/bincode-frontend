#include<sfe/command-palette.hpp>
#include<cppp/assert.hpp>
namespace sfe{
    static char8_t casefold(char8_t c){
        return static_cast<char8_t>(tolower(static_cast<int>(c)));
    }
    bool matches_after(cppp::sv name,cppp::sv query,std::size_t pos){
        if(query.size() > name.size()) return false;
        for(std::size_t i=pos;i<query.size();++i){
            if(casefold(name[i]) != casefold(query[i])) return false;
        }
        return true;
    }
}
