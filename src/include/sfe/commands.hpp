#pragma once
#include<cppp/string.hpp> // command names
#include<cppp/strmap.hpp>
#include<numeric>
#include<vector>
#include"graphics.hpp"
namespace sfe{
    using namespace std::literals;
    class Window;
    class Command{
        void(*_exec)(Window&,cppp::sv,void*);
        void* payload;
        public:
            Command(void(*e)(Window&,cppp::sv,void*),void* pl=nullptr) : _exec(e), payload(pl){}
            void exec(Window& ed,cppp::sv sv) const{
                return _exec(ed,sv,payload);
            }
    };
    class CommandSet{
        cppp::ordered_strmap<Command> cmdv;
        public:
            using entry_type = cppp::ordered_strmap<Command>::value_type;
            using iterator_type = cppp::ordered_strmap<Command>::const_iterator;
            void add(cppp::str&& n,Command c){
                cmdv.try_emplace(std::move(n),c);
            }
            const cppp::ordered_strmap<Command>& commands() const{
                return cmdv;
            }
    };
}
