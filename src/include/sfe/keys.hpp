#pragma once
#include"commons.hpp"
#include"commands.hpp"
#include"uitree.hpp"
#include<SDL3/SDL_keycode.h>
#include<SDL3/SDL_events.h>
#include<cppp/string.hpp> // stringifying keybinds
#include<bbe/ast.hpp>
#include<utility>
namespace sfe{
    enum class KeyModifiers : std::uint8_t{
        NONE = 0_u8,
        CTRL = 1_u8,
        SHIFT = 2_u8,
        ALT = 4_u8
    };
    // findable by ADL
    inline KeyModifiers operator|(KeyModifiers lhs,KeyModifiers rhs){
        return static_cast<KeyModifiers>(std::to_underlying(lhs) | std::to_underlying(rhs));
    }
    inline KeyModifiers& operator|=(KeyModifiers& lhs,KeyModifiers rhs){
        return lhs = (lhs | rhs);
    }
    inline bool operator&(KeyModifiers lhs,KeyModifiers rhs){
        return std::to_underlying(lhs) & std::to_underlying(rhs);
    }
    inline KeyModifiers keymods_from_sdl(SDL_Keymod sk){
        KeyModifiers result = KeyModifiers::NONE;
        if(sk & SDL_KMOD_CTRL) result |= KeyModifiers::CTRL;
        if(sk & SDL_KMOD_ALT) result |= KeyModifiers::ALT;
        if(sk & SDL_KMOD_SHIFT) result |= KeyModifiers::SHIFT;
        return result;
    }
    class Keypress{
        SDL_Keycode _key;
        KeyModifiers _mods;
        public:
            Keypress(KeyModifiers m,SDL_Keycode k) : _key(k), _mods(m){}
            Keypress(SDL_Keycode k) : Keypress(KeyModifiers::NONE,k){}
            Keypress(const SDL_KeyboardEvent& ke) : Keypress(keymods_from_sdl(ke.mod),ke.key){}
            cppp::str name() const{
                cppp::str s;
                if(_mods & KeyModifiers::CTRL){
                    s.append(u8"Ctrl-"s);
                }
                if(_mods & KeyModifiers::SHIFT){
                    s.append(u8"Shift-"s);
                }
                if(_mods & KeyModifiers::ALT){
                    s.append(u8"Alt-"s);
                }
                const char* p = SDL_GetKeyName(_key);
                while(char c=*p++){
                    s.push_back(static_cast<char8_t>(c));
                }
                return s;
            }
            SDL_Keycode key() const{
                return _key;
            }
            KeyModifiers mods() const{
                return _mods;
            }
            bool modless(){
                return !(_mods&(KeyModifiers::CTRL|KeyModifiers::SHIFT|KeyModifiers::ALT));
            }
            bool operator==(const Keypress& other) const{
                return _key == other._key && _mods == other._mods;
            }
    };
}
namespace std{
    template<>
    struct hash<sfe::Keypress>{
        static size_t operator()(sfe::Keypress rec){
            return static_cast<size_t>(rec.key()) ^ static_cast<size_t>(rec.mods());
        }
    };
}
namespace sfe{
    class Window;
    class HotkeyRecords{
        std::unordered_map<Keypress,Command> cmd;
        public:
            void add(Keypress k,Command c){
                cmd.insert_or_assign(k,c);
            }
            bool handle(Window& e,Keypress k) const{
                if(auto it=cmd.find(k);it!=cmd.end()){
                    it->second.exec(e,u8""sv);
                    return true;
                }
                return false;
            }
    };
    struct ANodeProperties{
        constexpr static std::uint32_t N_ARY = std::numeric_limits<std::uint32_t>::max();
        bbe::NodeType nt;
        std::uint32_t prim;
        std::uint32_t arity;
    };
    struct CTNodeProperties{
        MTSCompoundTypeCategory cat;
        std::size_t arity;
    };
    class CodeEntry;
    class NodeKeyConfig{
        std::unordered_map<Keypress,ANodeProperties> canodes;
        std::unordered_map<Keypress,ANodeProperties> lanodes;
        std::unordered_map<Keypress,CTNodeProperties> ctnodes;
        std::unordered_map<Keypress,bbe::type_id> dtnodes;
        public:
            void register_can(Keypress kc,ANodeProperties prop){
                canodes.try_emplace(kc,prop);
            }
            void register_ctn(Keypress kc,CTNodeProperties prop){
                ctnodes.try_emplace(kc,prop);
            }
            void register_lan(Keypress kc,ANodeProperties prop){
                lanodes.try_emplace(kc,prop);
            }
            void register_dtn(Keypress kc,bbe::type_id dtid){
                dtnodes.try_emplace(kc,dtid);
            }
            bool handle(CodeEntry& e,Keypress k) const;
    };
}
