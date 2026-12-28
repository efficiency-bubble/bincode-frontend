#pragma once
#include<bbe/project_entity_pool.hpp>
#include<SDL3/SDL_events.h>
#include<cppp/variant.hpp>
#include<cppp/string.hpp> // textbox buffer
#include<sgl/window.hpp>
#include<bbe/error.hpp>
#include<cppp/rtl.hpp>
#include<optional>
#include<stack>
#include"uitree.hpp"
#include"toast.hpp"
#include"command-palette.hpp"
#include"autocomplete.hpp"
#include"color-picker.hpp"
#include"keys.hpp"
#include"project.hpp"
namespace sfe{
    class CodeEntry{
        UICursor _cursor;
        void navigate(bool right,bool fast);
        public:
            CodeEntry(ProjectVisualNode&& root) : _cursor(std::move(root)){}
            const bbe::ProjectEntitiesPool& proj() const{
                return root().get();
            }
            const ProjectVisualNode& root() const{
                return _cursor.root();
            }
            ProjectVisualNode& root(){
                return _cursor.root();
            }
            void render_full(const GraphicsContext& gc,const Project& proj,cppp::fvec2& pos,bool altmode,ASTDNDContext& adc){
                root().draw(gc,proj,_cursor,pos,altmode,adc);
            }
            const UICursor& cursor() const{
                return _cursor;
            }
            UICursor& cursor(){
                return _cursor;
            }
            void keydown(Keypress);
    };
    enum class TextboxTargetType{
        COMMAND_PALETTE SFE_ANNOT(CommandPalette),
        AUTOCOMPLETE SFE_ANNOT(FunctionAutocompletePalette),
        RAW_STRING SFE_ANNOT(cppp::str)
    };
    using TextboxTarget = cppp::pointer_variant<TextboxTargetType,cppp::ConstnessMode::PROPAGATE>;
    class Textbox{
        const cppp::str* buffer;
        cppp::uvec3 area;
        float font_size;
        float x_end_buf;
        TextboxTarget target;
        void update_buffer_ref(){
            switch(target.tag()){
                case TextboxTargetType::COMMAND_PALETTE:
                    buffer = &ctarget().buffer;
                    return;
                case TextboxTargetType::AUTOCOMPLETE:
                    buffer = &atarget().buffer;
                    return;
                case TextboxTargetType::RAW_STRING:
                    buffer = &ntarget();
                    return;
            }
            cppp::unreachable();
        }
        public:
            Textbox(){}
            void set(cppp::uvec3 a,float s,TextboxTarget t){
                area = a;
                font_size = s;
                target = t;
                update_buffer_ref();
            }
            void reset(){
                target.reset();
            }
            explicit operator bool() const{
                return static_cast<bool>(target);
            }
            cppp::uvec2 position() const{
                return {area.x(),area.y()};
            }
            const cppp::str& text() const{
                return *buffer;
            }
            void append(cppp::sv more){
                switch(target.tag()){
                    case TextboxTargetType::COMMAND_PALETTE:
                        ctarget().append(more);
                        break;
                    case TextboxTargetType::AUTOCOMPLETE:
                        atarget().append(more);
                        break;
                    case TextboxTargetType::RAW_STRING:
                        ntarget().append(more);
                        break;
                }
            }
            void backspace(){
                if(buffer->empty()) return;
                switch(target.tag()){
                    case TextboxTargetType::COMMAND_PALETTE:
                        ctarget().backspace();
                        break;
                    case TextboxTargetType::AUTOCOMPLETE:
                        atarget().backspace();
                        break;
                    case TextboxTargetType::RAW_STRING:
                        ntarget().pop_back();
                        break;
                }
            }
            float scale() const{
                return font_size;
            }
            TextboxTargetType target_type() const{
                return target.tag();
            }
            const CommandPalette& ctarget() const{
                return target.get<TextboxTargetType::COMMAND_PALETTE>();
            }
            CommandPalette& ctarget(){
                return target.get<TextboxTargetType::COMMAND_PALETTE>();
            }
            const cppp::str& ntarget() const{
                return target.get<TextboxTargetType::RAW_STRING>();
            }
            cppp::str& ntarget(){
                return target.get<TextboxTargetType::RAW_STRING>();
            }
            const FunctionAutocompletePalette& atarget() const{
                return target.get<TextboxTargetType::AUTOCOMPLETE>();
            }
            FunctionAutocompletePalette& atarget(){
                return target.get<TextboxTargetType::AUTOCOMPLETE>();
            }
            void update(sgl::Window& win,const GraphicsContext& gc) const{
                SDL_Rect rect{
                    .x = static_cast<int>(area.x()),
                    .y = static_cast<int>(area.y()),
                    .w = static_cast<int>(area.z()),
                    .h = static_cast<int>(gc.line_height() * font_size)
                };
                SDL_SetTextInputArea(win.native_handle(),&rect,0 /* TODO: calculate window coordinates offset from HB and pass it in */);
            }
    };
    class Window{
        constexpr static float COMMAND_PALETTE_FONT_SCALE = 0.5f;
        Project* pr;
        sgl::Window w;
        CodeEntry ce;
        GraphicsContext gc;
        CommandSet cs;
        HotkeyRecords hr;
        ColorPicker pk;
        CommandPalette cp;
        FunctionAutocompletePalette facp;
        Toast _toast;
        Textbox textbox;
        cppp::str preedit;
        ASTDNDContext _adc;
        template<typename Pal>
        void handle_key(Pal& pal,SDL_Keycode key){
            switch(key){
                case SDLK_RETURN:
                    pal.execute_selected(*this);
                    [[fallthrough]];
                case SDLK_ESCAPE:
                    pal.close();
                    remove_textbox();
                    return;
                case SDLK_DOWN:
                    pal.next();
                    return;
                case SDLK_UP:
                    pal.prev();
                    return;
            }
        }
        public:
            Window(Project& pr,cppp::uvec2 sd,sgl::CachedFont&& f,float scale) : pr(&pr), w(u8"edBCC (SGL)"s,sd.x(),sd.y(),SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY), ce(pr.entities()), gc(cppp::fvec2(sd)/w.display_scale(),std::move(f),scale), cp(cs), facp(pr){}
            void set_textbox(cppp::uvec3 area,float size,TextboxTarget target){
                if(!textbox){
                    SDL_StartTextInput(w.native_handle());
                }
                textbox.set(area,size,target);
                textbox.update(w,gc);
            }
            void remove_textbox(){
                textbox.reset();
                SDL_StopTextInput(w.native_handle());
            }
            const Project& project() const{
                return *pr;
            }
            Project& project(){
                return *pr;
            }
            const Toast& toast() const{
                return _toast;
            }
            Toast& toast(){
                return _toast;
            }
            const sgl::Window& system_window() const{
                return w;
            }
            sgl::Window& system_window(){
                return w;
            }
            const GraphicsContext& graphics_context() const{
                return gc;
            }
            GraphicsContext& graphics_context(){
                return gc;
            }
            const CodeEntry& code() const{
                return ce;
            }
            CodeEntry& code(){
                return ce;
            }
            const ASTDNDContext& adc() const{
                return _adc;
            }
            ASTDNDContext& adc(){
                return _adc;
            }
            void open_command_palette(){
                cp.open();
                set_textbox(get_overlay_top_edge(),COMMAND_PALETTE_FONT_SCALE,{TextboxTargetType::COMMAND_PALETTE,&cp});
            }
            void start_autocomplete(ASTVisualNode& an){
                facp.open(an);
                set_textbox(get_overlay_top_edge(),COMMAND_PALETTE_FONT_SCALE,{TextboxTargetType::AUTOCOMPLETE,&facp});
            }
            void preedit_set(std::uint32_t begin,std::uint32_t span,const char* data){
                CPPP_ASSERT(!begin);
                static_cast<void>(span); // TODO
                preedit.clear();
                while(char c=*data++){
                    preedit.push_back(static_cast<char8_t>(c));
                }
            }
            const ColorPicker& color_picker() const{
                return pk;
            }
            ColorPicker& color_picker(){
                return pk;
            }
            bool is_textbox_open() const{
                return static_cast<bool>(textbox);
            }
            bool is_command_palette_open() const{
                return textbox && textbox.target_type() == TextboxTargetType::COMMAND_PALETTE;
            }
            const CommandPalette& command_palette() const{
                return cp;
            }
            CommandPalette& command_palette(){
                return cp;
            }
            void add_command(cppp::str&& name,Command c){
                cs.add(std::move(name),c);
            }
            void add_command(Keypress hotkey,Command c){
                hr.add(hotkey,c);
            }
            void add_command(cppp::str&& name,Keypress hotkey,Command c){
                add_command(std::move(name),c);
                add_command(hotkey,c);
            }
            void textinput(cppp::sv s){
                if(textbox){
                    textbox.append(s);
                }
            }
            void keydown(Keypress kp){
                bool hasmods = kp.mods()&(KeyModifiers::CTRL|KeyModifiers::SHIFT|KeyModifiers::ALT);
                if(textbox){
                    if(!hasmods){
                        switch(kp.key()){
                            case SDLK_BACKSPACE:
                                textbox.backspace();
                                break;
                            default: 
                                switch(textbox.target_type()){
                                    case TextboxTargetType::COMMAND_PALETTE:
                                        handle_key(cp,kp.key());
                                        break;
                                    case TextboxTargetType::AUTOCOMPLETE:
                                        handle_key(facp,kp.key());
                                        break;
                                    default:;
                                }
                                break;
                        }
                    }
                    return;
                }else if(pk.is_open()){
                    if(!hasmods){
                        if(kp.key() == SDLK_ESCAPE) pk.close();
                    }
                    return;
                }
                if(!hr.handle(*this,kp)){
                    ce.keydown(kp);
                }
            }
            void render_code(float scroll,bool altmode){
                ce.render_full(gc,*pr,cppp::rtl<cppp::fvec2>({10.0f,10.0f+gc.line_height()*0.65f+gc.ascender()-scroll}),altmode,_adc);
            }
            cppp::fvec3 get_overlay_top_edge() const{
                float half_winw = gc.cmap().win_size().x()/2.0f;
                return {half_winw*0.4f,10.0f,half_winw*1.2f};
            }
            void render_overlay(){
                if(pk.is_open()){
                    pk.render(gc,{gc.cmap().win_size().x()-310.0f,10.0f});
                }
                if(textbox){
                    if(textbox.target_type() == TextboxTargetType::COMMAND_PALETTE){
                        cppp::fvec3 top_edge = get_overlay_top_edge();
                        cp.render(gc,{top_edge.x(),top_edge.y()},top_edge.z(),COMMAND_PALETTE_FONT_SCALE);
                    }else if(textbox.target_type() == TextboxTargetType::AUTOCOMPLETE){
                        cppp::fvec3 top_edge = get_overlay_top_edge();
                        facp.render(gc,{top_edge.x(),top_edge.y()},top_edge.z(),COMMAND_PALETTE_FONT_SCALE);
                    }
                    cppp::fvec2 cursor = textbox.position();
                    cursor.y() += gc.ascender() * textbox.scale();
                    gc.draw_text_at_cursor(textbox.text(),cursor,textbox.scale(),WHITE);
                    gc.draw_text_at_cursor(preedit,cursor,textbox.scale(),WHITE);
                }
                _adc.draw(gc,*pr,ce.cursor(),gc.cmap().win_size().x()-10.0f,false);
            }
    };
}
