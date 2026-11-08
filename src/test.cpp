#include<sfe/toast.hpp>
#include<sfe/editor.hpp>
#include<sfe/name.hpp>
#include<sfe/builtin-commands.hpp>
#include<sfe/achievements.hpp>
#include<cppp/format.hpp>
#include<cppp/debug.hpp>
#include<cppp/int.hpp>
#include<sgl/sgl.hpp>
#include<bbe/bbe.hpp>
#include<filesystem>
#include<cstring>
using namespace std::literals;
using namespace cppp::literals;
sgl::FreeType ftlib;
sgl::CachedFont code_font(){
    sgl::CachedFont gc{ftlib.load_font_from_fc(u8"Consolas"s),sgl::SdfMode::DIRECT};
    gc.font().init_width_pt(15_u32<<6uz,191_u32,191_u32);
    return gc;
}
cppp::fvec3 new_chroma(){
    constexpr static std::array chromas{
        cppp::fvec3{0.11764705882352941f,0.6470588235294118f,0.8980392156862745f},
        cppp::fvec3{0.5137254901960784f,0.9019607843137255f,0.11764705882352941f},
        cppp::fvec3{0.9254901960784314f,0.2901960784313726f,0.7529411764705882f},
        cppp::fvec3{0.9294117647058824f,0.47843137254901963f,0.2901960784313726f}
    };
    static std::size_t i = 0uz;
    cppp::fvec3 ret = chromas[i++];
    if(i == chromas.size()) i = 0uz;
    return ret;
}
bool handle_numeric(sfe::ASTVisualNode& sel,SDL_Keycode key,sfe::Toast& toast){
    switch(key){
        case SDLK_BACKSPACE:
            if(sel.get().getp32()){
                sel.setp32(sel.get().getp32() / 10);
                return true;
            }
            break;
        case SDLK_0: case SDLK_1: case SDLK_2: case SDLK_3: case SDLK_4:
        case SDLK_5: case SDLK_6: case SDLK_7: case SDLK_8: case SDLK_9: {
            std::uint64_t new_num = static_cast<std::uint64_t>(sel.get().getp32())*10+static_cast<std::uint64_t>(key-SDLK_0);
            if(std::in_range<std::uint32_t>(new_num)){
                sel.setp32(static_cast<std::uint32_t>(new_num));
            }else{
                using namespace std::chrono_literals;
                toast.reset(u8"Overflow!"s,810ms);
            }
            return true;
        }
    }
    return false;
}
bool keydown(sfe::Toast& toast,sfe::Project& proj,sfe::CodeEntry& ed,const sfe::NodeKeyConfig& kc,sfe::Keypress ke){
    if(kc.handle(ed,ke)) return true;
    sfe::MutableVisualNodeReference sel = ed.cursor().selected();
    switch(sel.type()){
        case sfe::VisualNodeType::A: {
            switch(sel.a().get().type()){
                using enum bbe::NodeType;
                case BOOL:
                    if(ke.key() == SDLK_RETURN){
                        sel.a().setp32(1_u32-sel.a().get().getp32());
                        return true;
                    }
                    break;
                case UINT32: case FNSYM: case COMMA: case PACKIND: case GETVAR: case HAVEVAR: case EXTERN_OR_INTRIN:
                    if(ed.cursor().is_after()){
                        if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                            if(handle_numeric(sel.a(),ke.key(),toast)) return true;
                        }
                    }
                    break;
                case OVERCALL:
                    if(ed.cursor().is_after()){
                        if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                            if(handle_numeric(sel.a(),ke.key(),toast)) return true;
                        }
                    }
                    [[fallthrough]];
                case CALL:
                    switch(ke.key()){
                        case SDLK_RETURN:
                            sel.a().append({bbe::NodeType::NTYPE,0});
                            break;
                    }
                    break;
                default:;
            }
            if(ed.cursor().selected2().type() == sfe::VisualNodeType::A && ed.cursor().selected2().a().get().type() == bbe::NodeType::COMMA){
                if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))&&ke.key()==SDLK_RETURN){
                    std::size_t indx = ed.cursor().index_of_selection();
                    bool aft = ed.cursor().is_after();
                    ed.cursor().leave();
                    ed.cursor().selected().a().insert(cppp::assume_cast<std::uint32_t>(indx+aft),bbe::NodeType::NTYPE);
                    ed.cursor().enter(indx+1uz,aft);
                }
            }
            break;
        }
        case sfe::VisualNodeType::F: {
            sfe::FunctionVisualNode& f = sel.f();
            if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                switch(ke.key()){
                    case SDLK_BACKSPACE:
                        ed.cursor().leave();
                        ed.cursor().selected().o().erasef(f.get());
                        break;
                    case SDLK_RETURN:
                        f.addp(proj.entities().types()[bbe::T_VOID]);
                        break;
                    case SDLK_F:
                        if(bbe::type_id tid=f.get().ast().result_type();tid != bbe::T_ERROR){
                            f.setr(proj.entities().types()[tid]);
                        }
                        break;
                }
            }
            break;
        }
        case sfe::VisualNodeType::O: {
            sfe::OverloadSetVisualNode& o = sel.o();
            if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                switch(ke.key()){
                    case SDLK_BACKSPACE:
                        ed.cursor().leave();
                        ed.cursor().selected().p().eraseo(o.get());
                        break;
                    case SDLK_RETURN: {
                        const bbe::TypeInfo& b_uint32{proj.entities().types()[bbe::T_UINT32]};
                        bbe::Function& fn = proj.entities().functions().emplace(bbe::FunctionSignature{b_uint32,{b_uint32}});
                        fn.cname() = cppp::format<u8"fn{}"_ts>(fn.index());
                        o.addf(fn);
                        break;
                    }
                }
            }
            break;
        }
        case sfe::VisualNodeType::P: {
            if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                switch(ke.key()){
                    case SDLK_RETURN: {
                        bbe::OverloadSet& os = proj.entities().overloads().emplace();
                        proj.names().name_overload_set(os.index(),{u8"_unnamed"s,new_chroma()});
                        ed.root().addo(os);
                        break;
                    }
                }
            }
            break;
        }
        case sfe::VisualNodeType::T: {
            sfe::TypeVisualNode& t = sel.t();
            if(!(ke.mods()&(sfe::KeyModifiers::CTRL|sfe::KeyModifiers::SHIFT|sfe::KeyModifiers::ALT))){
                if(t.type() == sfe::TypeVisualNodeType::CT){
                    if(t.ct() == sfe::MTSCompoundTypeCategory::PACK){
                        switch(ke.key()){
                            case SDLK_RETURN:
                                t.ctappend({sfe::vn_from_dt});
                                break;
                        }
                    }
                }else if(const bbe::TypeInfo* dt=t.dt()){
                    if(ed.cursor().is_after()){
                        switch(ke.key()){
                            case SDLK_BACKSPACE:
                                if(dt->index()){
                                    t.dtset(proj.entities().types()[dt->index() / 10]);
                                    return true;
                                }
                                break;
                            case SDLK_0: case SDLK_1: case SDLK_2: case SDLK_3: case SDLK_4:
                            case SDLK_5: case SDLK_6: case SDLK_7: case SDLK_8: case SDLK_9: {
                                std::uint64_t new_num = static_cast<std::uint64_t>(dt->index())*10+static_cast<std::uint64_t>(ke.key()-SDLK_0);
                                if(std::in_range<bbe::type_id>(new_num) && static_cast<bbe::type_id>(new_num) < proj.entities().types().size()){
                                    const bbe::TypeInfo& dt = proj.entities().types()[static_cast<bbe::type_id>(new_num)];
                                    if(dt.type() == bbe::TypeCategory::DTYPE){
                                        t.dtset(dt);
                                    }else{
                                        using namespace std::chrono_literals;
                                        toast.reset(u8"Not a dtype!"s,810ms);
                                    }
                                }else{
                                    using namespace std::chrono_literals;
                                    toast.reset(u8"Overflow!"s,810ms);
                                }
                                return true;
                            }
                        }
                    }
                }else{
                    switch(ke.key()){
                        case SDLK_F:
                            t.dtset(proj.entities().types()[bbe::T_VOID]);
                            break;
                    }
                }
            }
            break;
        }
    }
    return false;
}
cppp::fvec3 coltype(bbe::type_id tid,const bbe::TypeDatabase& tdb){
    switch(tid){
        case bbe::T_VOID:
            return {0.7f};
        case bbe::T_UINT32:
            return {0.23137254901960785f,0.8509803921568627f,0.9215686274509803f};
        case bbe::T_UINT64:
            return {0.9215686274509803f,0.7647058823529411f,0.23137254901960785f};
        case bbe::T_BOOL:
            return {0.23529411764705882f,0.9176470588235294f,0.47058823529411764f};
        case bbe::T_ERROR:
            return {1.0f,0.0f,0.0f};
        default:
            if(tdb[tid].type() == bbe::TypeCategory::FUNCTION_POINTER){
                return {0.6274509803921569f,0.9568627450980393f,0.2235294117647059f};
            }
            return {0.8588235294117647f,0.23137254901960785f,0.9215686274509803f};
    }
}
int main(){
    if(!std::filesystem::exists(u8"timing_helper.o"sv) || std::filesystem::last_write_time(u8"timing_helper.cpp"sv) > std::filesystem::last_write_time(u8"timing_helper.o"sv)){
        if(int ret=std::system("g++ -O3 -m64 -std=c++26 -s -c timing_helper.cpp -o timing_helper.o")){
            throw std::runtime_error(std::format("precompiling timing_helper failed with: {}"sv,ret));
        }
    }
    sfe::Project proj;
    bbe::ErrorDatabase edb;
    sfe::NodeKeyConfig kc;
    kc.register_key({sfe::KeyModifiers::SHIFT,SDLK_9},{bbe::NodeType::CALL,0,2});
    kc.register_key(SDLK_COMMA,{bbe::NodeType::COMMA,0,2});
    kc.register_key(SDLK_LEFTBRACKET,{bbe::NodeType::PACKIND,0,1});
    kc.register_key({sfe::KeyModifiers::SHIFT,SDLK_8},{bbe::NodeType::DEREF,0,1});
    kc.register_key({sfe::KeyModifiers::SHIFT,SDLK_7},{bbe::NodeType::ADDROF,0,1});
    kc.register_key({sfe::KeyModifiers::SHIFT,SDLK_SLASH},{bbe::NodeType::FORK,0,3});
    
    kc.register_node(SDLK_A,{bbe::NodeType::ARG,0,0});
    kc.register_node(SDLK_C,{bbe::NodeType::OVERCALL,0,0});
    kc.register_node(SDLK_E,{bbe::NodeType::BOOL,0,0});
    kc.register_node(SDLK_D,{bbe::NodeType::UINT32,0,0});
    kc.register_node(SDLK_S,{bbe::NodeType::SINT32,0,0});
    kc.register_node(SDLK_F,{bbe::NodeType::FNSYM,0,0});
    kc.register_node(SDLK_V,{bbe::NodeType::GETVAR,0,0});
    kc.register_node(SDLK_L,{bbe::NodeType::HAVEVAR,0,2});
    kc.register_node(SDLK_Q,{bbe::NodeType::EXTERN_OR_INTRIN,0,0});
    kc.register_node({sfe::KeyModifiers::SHIFT,SDLK_Q},{bbe::NodeType::EXTERN_OR_INTRIN,bbe::Function::INTR_EXTERN,0});
    kc.register_node({sfe::KeyModifiers::SHIFT,SDLK_LEFTBRACKET},{bbe::NodeType::PACK,0,1});
    
    proj.names().name_defined_type(proj.entities().types()[bbe::T_VOID],{u8"void"s,sfe::WHITE});
    proj.names().name_defined_type(proj.entities().types()[bbe::T_BOOL],{u8"bool"s,sfe::WHITE});
    proj.names().name_defined_type(proj.entities().types()[bbe::T_UINT32],{u8"uint32_t"s,sfe::WHITE});
    proj.names().name_defined_type(proj.entities().types()[bbe::T_UINT64],{u8"uint64_t"s,sfe::WHITE});
    proj.names().name_defined_type(proj.entities().types()[bbe::T_INT32],{u8"int32_t"s,sfe::WHITE});
    proj.names().name_defined_type(proj.entities().types()[bbe::T_INT64],{u8"int64_t"s,sfe::WHITE});
    
    {
        const bbe::TypeInfo& b_uint32{proj.entities().types()[bbe::T_UINT32]};
        bbe::Function& fn = proj.entities().functions().emplace(u8"example"s,bbe::FunctionSignature{b_uint32,{b_uint32}});
        bbe::OverloadSet& os = proj.entities().overloads().emplace();
        os.add(fn);
        proj.names().name_overload_set(os.index(),{u8"testfn"s,new_chroma()});
        fn.ast() = {bbe::NodeType::NTYPE};
    }
    
    SDL_SetHint(SDL_HINT_INVALID_PARAM_CHECKS,"1");
    SDL_SetAppMetadata("edBCC (SGL)",nullptr,"edbcc.cpp");
    SDL_InitSubSystem(SDL_INIT_VIDEO);
    
    #ifdef SFE_ENABLE_ACHIEVEMENTS
    sfe::AchievementDB adb;
    #endif

    { // scope for all GL objects. Their dtors must run before we destroy everything with SDL_Quit().
    constexpr cppp::uvec2 SD{1200_u32,600_u32};
    sfe::Window ed{proj,SD,code_font(),0.8f};
    glClearColor(0.0f,0.0f,0.0f,1.0f);
    glEnable(GL_CULL_FACE);
    glLineWidth(3.0f);
    sgl::init_gl_for_text();
    
    if(!SDL_GL_SetSwapInterval(-1)) SDL_GL_SetSwapInterval(1);
    
    ed.add_command(u8"open command palette"s,SDLK_F1,sfe::commands::open_command_palette);
    ed.add_command(u8"rename selection"s,SDLK_F2,sfe::commands::rename_selection);
    ed.add_command(u8"change function cname"s,{sfe::KeyModifiers::CTRL,SDLK_F2},sfe::commands::re_cname_selection);
    ed.add_command(u8"recolor"s,SDLK_F3,sfe::commands::recolor_selection);
    ed.add_command(u8"save"s,{sfe::KeyModifiers::CTRL,SDLK_S},sfe::commands::save);
    ed.add_command(u8"load"s,{sfe::KeyModifiers::CTRL,SDLK_O},sfe::commands::load);
    ed.add_command({sfe::KeyModifiers::CTRL,SDLK_UP},{sfe::commands::adjc,&ed});
    ed.add_command({sfe::KeyModifiers::CTRL,SDLK_DOWN},{sfe::commands::adjc,nullptr});
    ed.add_command(u8"reset cursor"s,SDLK_F8,sfe::commands::reset_cursor);
    ed.add_command(u8"inline function"s,sfe::commands::inline_function);
    ed.add_command(u8"garbage collect type database"s,{sfe::commands::gc,
    #ifdef SFE_ENABLE_ACHIEVEMENTS
        &adb
    #else
        nullptr
    #endif
    });
    ed.add_command(u8"exit"s,sfe::commands::quit);
    ed.add_command(u8"debug selection"s,SDLK_F7,sfe::commands::debug_selection);
    ed.add_command(u8"compile code for x86"s,SDLK_F6,{sfe::commands::compile_and_run,&edb});
    ed.add_command(u8"interpret code"s,SDLK_F5,{sfe::commands::interpret,&edb});
    
    const float SCROLL_SENSITIVITY = 1.0f;
    const float ZOOM_SENSITIVITY = 0.3f;
    const float MIN_ZOOM = 0.05f;
    float y_scroll = 0.0f;
    
    while(true){
        const bool* keys = SDL_GetKeyboardState(nullptr);
        for(const auto& e : sgl::events()){
            switch(e.type){
                case SDL_EVENT_QUIT: goto cleanup;
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                    glViewport(0,0,e.window.data1,e.window.data2);
                    break;
                case SDL_EVENT_WINDOW_RESIZED:
                    ed.graphics_context().update_window(cppp::fvec2(cppp::vec2(e.window.data1,e.window.data2))/ed.system_window().display_scale());
                    break;
                case SDL_EVENT_TEXT_EDITING:
                    ed.preedit_set(static_cast<std::uint32_t>(e.edit.start),static_cast<std::uint32_t>(e.edit.length),e.edit.text);
                    break;
                case SDL_EVENT_TEXT_INPUT: {
                    std::size_t len = std::strlen(e.text.text);
                    ed.textinput({std::start_lifetime_as_array<char8_t>(e.text.text,len),len});
                    break;
                }
                case SDL_EVENT_KEY_DOWN: {
                    sfe::Keypress kp{e.key};
                    if(ed.is_textbox_open() || ed.color_picker().is_open() || !keydown(ed.toast(),proj,ed.code(),kc,kp)){
                        ed.keydown(kp);
                    }
                    edb.clear();
                    for(auto& f : proj.entities().functions()){
                        if(!f.is_intrin()){
                            f.recalculate_types(proj.entities(),edb);
                        }
                    }
                    for(const auto pel : ed.code().cursor().path_elements() | std::views::reverse){
                        if(pel.p.type() == sfe::VisualNodeType::F){
                            pel.p.f().twriteback(proj.entities().types());
                        }
                    }
                    break;
                }
                case SDL_EVENT_MOUSE_WHEEL:
                    if(keys[SDL_SCANCODE_LCTRL]){
                        float fact = std::max(std::exp(e.wheel.y * ZOOM_SENSITIVITY),MIN_ZOOM / ed.graphics_context().get_zoom());
                        ed.graphics_context().set_zoom(ed.graphics_context().get_zoom() * fact);
                        y_scroll *= fact;
                    }else{
                        y_scroll = std::max(y_scroll - e.wheel.y * SCROLL_SENSITIVITY * ed.graphics_context().line_height(),0.0f);
                    }
                    break;
            }
        }
        if(ed.color_picker().is_open()){
            cppp::fvec3 hsv = ed.color_picker().get_hsv();
            hsv.x() += (keys[SDL_SCANCODE_LSHIFT]-keys[SDL_SCANCODE_LCTRL]) * 0.02f;
            if(hsv.x() < 0.0f) hsv.x() += 6.0f;
            else if(hsv.x() >= 6.0f) hsv.x() -= 6.0f;
            hsv.y() = std::clamp(hsv.y() + (keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A]) * 0.01f,0.0f,1.0f);
            hsv.z() = std::clamp(hsv.z() + (keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S]) * 0.01f,0.0f,1.0f);
            ed.color_picker().set_hsv(hsv);
        }
        glClear(GL_COLOR_BUFFER_BIT);
        ed.render_code(edb,proj.names(),y_scroll,keys[SDL_SCANCODE_LALT]);
        if(ed.toast().alive()){
            ed.graphics_context().draw_text(ed.toast().message(),{10.0f,10.0f+ed.graphics_context().ascender()*0.6f},0.6f,{1.0f,0.0f,0.0f});
        }
        if(ed.code().cursor().selected().type() == sfe::VisualNodeType::A){
            const bbe::ASTNode& an = ed.code().cursor().selected().a().get();
            constexpr static float DIAG_TEXT_SCALE = 0.65f;
            float winheight_f = ed.graphics_context().cmap().win_size().y();
            float y = winheight_f * 0.75f + ed.graphics_context().ascender()*DIAG_TEXT_SCALE;
            for(const auto& em : edb.query(&an)){
                ed.graphics_context().draw_text(em.reason(),{10.0f,y},DIAG_TEXT_SCALE,{1.0f,0.0f,0.0f});
            }
            bbe::type_id rt = an.result_type();
            ed.graphics_context().draw_text(rt==bbe::T_ERROR?u8"error-type"s:proj.names().display_type_name(proj.entities().types()[rt]),{10.0f,winheight_f-8.0f+ed.graphics_context().descender()*DIAG_TEXT_SCALE},DIAG_TEXT_SCALE,coltype(rt,proj.entities().types()));
        }
        ed.render_overlay();
        #ifdef SFE_ENABLE_ACHIEVEMENTS
        adb.queue.render(ed.graphics_context(),{10.0f,10.0f});
        #endif
        ed.system_window().flip();
    }
    }
    cleanup:
    SDL_Quit();
    return 0;
}
