#include<sfe/command-palette.hpp>
#include<cppp/assert.hpp>
namespace sfe{
    static char8_t casefold(char8_t c){
        return static_cast<char8_t>(tolower(static_cast<int>(c)));
    }
    bool CommandPaletteState::matches(entry_type ent,const cppp::str& buf,std::size_t pos) const{
        cppp::sv main = buf.subview(0uz,buf.find_first_of(u8'/'));
        if(main.size() > name(ent).size()) return false;
        for(std::size_t i=pos;i<main.size();++i){
            if(casefold(name(ent)[i]) != casefold(main[i])) return false;
        }
        return true;
    }
}
