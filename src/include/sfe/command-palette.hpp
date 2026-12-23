#pragma once
#include"commands.hpp"
#include"palette.hpp"
#include<ranges>
namespace sfe{
    class CommandPaletteState : public std::ranges::view_interface<CommandPaletteState>{
        const CommandSet* commands;
        public:
            CommandPaletteState(const CommandSet& c) : commands(&c){}
            class iterator;
            class entry_type{
                const CommandSet::entry_type* p;
                friend iterator;
                friend CommandPaletteState;
                entry_type(const CommandSet::entry_type& e) : p(&e){}
            };
            class iterator{
                CommandSet::iterator_type it;
                friend CommandPaletteState;
                iterator(CommandSet::iterator_type i) : it(i){}
                public:
                    iterator() = default;
                    using difference_type = std::ptrdiff_t;
                    using value_type = entry_type;
                    friend bool operator==(iterator lhs,iterator rhs){
                        return lhs.it == rhs.it;
                    }
                    entry_type operator*() const{
                        return *it;
                    }
                    iterator& operator++(){
                        ++it;
                        return *this;
                    }
                    iterator operator++(int) const{
                        iterator dup{*this};
                        return ++dup;
                    }
            };
            using const_iterator = iterator;
            iterator begin() const{
                return commands->commands().begin();
            }
            iterator end() const{
                return commands->commands().end();
            }
            static cppp::sv name(entry_type ent){
                return ent.p->first;
            }
            bool matches(entry_type ent,const cppp::str& buf,std::size_t pos) const{
                cppp::sv main = buf.subview(0uz,buf.find_first_of(u8'/'));
                return matches_after(name(ent),main,pos);
            }
            static void open(){}
            static bool equals(entry_type lhs,entry_type rhs){
                return lhs.p == rhs.p;
            }
            static void run(entry_type ent,const Palette<CommandPaletteState>& pal,Window& ed){
                cppp::sv text = pal.text();
                if(std::size_t pos=text.find_first_of(u8'/')+1uz;pos){
                    ent.p->second.exec(ed,text.substr(pos));
                }else{
                    ent.p->second.exec(ed,u8""sv);
                }
            }
    };
    using CommandPalette = Palette<CommandPaletteState>;
}
