#pragma once
#include<cppp/string.hpp>
#include<cppp/debug.hpp>
#include<concepts>
#include<cstdint>
#include<vector>
namespace sfe{
    bool matches_after(cppp::sv name,cppp::sv query,std::size_t pos);
    template<typename State>
    class Palette{
        friend class Textbox;
        cppp::str buffer;
        std::vector<typename State::entry_type> candidates;
        std::size_t selection;
        [[no_unique_address]] State _state;
        public:
            template<typename ...T>
            Palette(T&& ...v) : _state(std::forward<T>(v)...){}
            void append(cppp::sv more){
                std::size_t previous_length = buffer.size();
                buffer.append(more);
                selection = 0uz;
                std::erase_if(candidates,[this,previous_length](const State::entry_type& v){return !_state.matches(v,buffer,previous_length);});
            }
            void backspace(){
                buffer.pop_back();
                candidates.clear();
                selection = 0uz;
                for(auto&& el : _state){
                    if(_state.matches(el,buffer,0uz)){
                        candidates.emplace_back(std::forward<decltype(el)>(el));
                    }
                }
            }
            State& state(){
                return _state;
            }
            const State& state() const{
                return _state;
            }
            cppp::sv text() const{
                return buffer;
            }
            void close(){
                buffer.clear();
                candidates.clear();
            }
            template<typename ...A>
            void open(A&& ...a){
                CPPP_ASSERT(candidates.empty());
                _state.open(std::forward<A>(a)...);
                candidates.assign_range(_state);
                selection = 0uz;
            }
            template<typename ...T>
            void execute_selected(T&& ...t) const{
                if(candidates.empty()) return;
                _state.run(candidates[selection],*this,std::forward<T>(t)...);
            }
            void next(){
                if(candidates.empty()) return;
                if(++selection == candidates.size()){
                    selection = 0;
                }
            }
            void prev(){
                if(candidates.empty()) return;
                if(selection){
                    --selection;
                }else{
                    selection = candidates.size()-1uz;
                }
            }
            void render(const GraphicsContext& gc,cppp::fvec2 pos,float width,float text_scale) const{
                const float padding = 2.0f * text_scale;
                const float line_height = gc.line_height() * text_scale;
                const float row_height = line_height + 2.0f * padding;
                const float ascender = gc.ascender() * text_scale + padding;
                const float left = pos.x();
                const float right = left + width;
                
                gc.rect(pos,cppp::fvec2{width,row_height},COMPAL_COLOR);
                
                pos.y() += ascender;
                for(std::size_t i=0uz;i<candidates.size();++i){
                    pos.y() += line_height;
                    gc.rect(pos - cppp::fvec2(0.0f,ascender),cppp::fvec2{width,row_height},i==selection?WHITE:COMPAL_COLOR);
                    gc.draw_wrapped_text_at_cursor(_state.name(candidates[i]),pos,right,left,text_scale,i==selection?BLACK:WHITE);
                    pos.x() = left;
                }
            }
    };
}
