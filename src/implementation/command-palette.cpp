#include<sfe/command-palette.hpp>
#include<cppp/assert.hpp>
namespace sfe{
    static char8_t casefold(char8_t c){
        return static_cast<char8_t>(tolower(static_cast<int>(c)));
    }
    static bool has_prefix(cppp::sv s,cppp::sv buf,std::size_t known){
        buf = buf.substr(0uz,buf.find_first_of(u8'/'));
        if(buf.size() > s.size()) return false;
        for(std::size_t i=known;i<buf.size();++i){
            if(casefold(s[i]) != casefold(buf[i])) return false;
        }
        return true;
    }
    void CommandPalette::append(cppp::sv more){
        std::size_t previous_length = buffer.size();
        buffer.append(more);
        if(!candidates.empty()){
            std::vector<const CommandSet::entry_type*> refined_candidates;
            std::size_t current_selection = std::exchange(selection,0uz);
            for(std::size_t i=0uz;i<candidates.size();++i){
                if(has_prefix(candidates[i]->first,buffer,previous_length)){
                    if(i == current_selection){
                        selection = refined_candidates.size();
                    }
                    refined_candidates.emplace_back(candidates[i]);
                }
            }
            candidates = std::move(refined_candidates);
        }
    }
    void CommandPalette::backspace(){
        buffer.pop_back();
        candidates.clear();
        for(const auto& el : commands->commands()){
            if(has_prefix(el.first,buffer,0uz)){
                candidates.emplace_back(&el);
            }
        }
        selection = 0uz;
    }
    void CommandPalette::render(const GraphicsContext& gc,cppp::fvec2 pos,float width,float text_scale) const{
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
            gc.draw_wrapped_text_at_cursor(candidates[i]->first,pos,right,left,text_scale,i==selection?BLACK:WHITE);
            pos.x() = left;
        }
    }
}
