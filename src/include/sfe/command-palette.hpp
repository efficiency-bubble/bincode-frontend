#pragma once
#include"commands.hpp"
#include<numeric>
namespace sfe{
    class CommandPalette{
        cppp::str buffer;
        friend class Textbox;
        
        const CommandSet* commands;
        std::vector<const CommandSet::entry_type*> candidates;
        std::size_t selection;
        void populate(){
            for(const auto& el : commands->commands()){
                candidates.emplace_back(&el);
            }
        }
        public:
            CommandPalette(const CommandSet& c) : commands(&c), selection(0uz){
                populate();
            }
            void append(cppp::sv more);
            void backspace();
            void reset(){
                buffer.clear();
                candidates.clear();
                populate();
            }
            void execute_selected(Window& w) const{
                if(candidates.empty()) return;
                std::size_t pos = buffer.find_first_of('/');
                candidates[selection]->second.exec(w,pos==buffer.npos?u8""sv:buffer.subview(pos+1uz));
            }
            void next(){
                if(!candidates.empty() && (++selection) == candidates.size()){
                    selection = 0;
                }
            }
            void prev(){
                if(selection){
                    --selection;
                }else{
                    selection = std::saturating_sub(candidates.size(),1uz);
                }
            }
            void render(const GraphicsContext& gc,cppp::fvec2 pos,float width,float text_scale) const;
    };
}
