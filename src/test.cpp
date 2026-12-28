#include<sfe/toast.hpp>
#include<sfe/editor.hpp>
#include<sfe/name.hpp>
#include<sfe/builtin-commands.hpp>
#include<sfe/achievements.hpp>
#include<cppp/static-functor.hpp>
#include<cppp/format.hpp>
#include<cppp/debug.hpp>
#include<cppp/int.hpp>
#include<sgl/sgl.hpp>
#include<bbe/bbe.hpp>
#include<filesystem>
#include<cstring>
using namespace std::literals;
using namespace cppp::literals;
static sgl::FreeType ftlib;
static sgl::CachedFont code_font(){
    sgl::CachedFont gc{ftlib.load_font_from_fc(u8"Consolas"s),sgl::SdfMode::DIRECT};
    gc.font().init_width_pt(15_u32<<6uz,191_u32,191_u32);
    return gc;
}
static cppp::fvec3 new_chroma(){
    constexpr static std::array chromas{
        cppp::fvec3{0.11764705882352941f,0.6470588235294118f,0.8980392156862745f},
        cppp::fvec3{0.5137254901960784f,0.9019607843137255f,0.11764705882352941f},
        cppp::fvec3{0.9254901960784314f,0.2901960784313726f,0.7529411764705882f},
        cppp::fvec3{0.9294117647058824f,0.47843137254901963f,0.2901960784313726f},
        cppp::fvec3{0.9254901960784314f,0.2901960784313726f,0.7529411764705882f}
    };
    static std::size_t i = 0uz;
    cppp::fvec3 ret = chromas[i++];
    if(i == chromas.size()) i = 0uz;
    return ret;
}
static bool handle_numeric(sfe::ASTVisualNode& sel,SDL_Keycode key,sfe::Toast& toast){
    switch(key){
        case SDLK_BACKSPACE:
            if(sel.p32()){
                sel.p32() /= 10;
                return true;
            }
            break;
        case SDLK_0: case SDLK_1: case SDLK_2: case SDLK_3: case SDLK_4:
        case SDLK_5: case SDLK_6: case SDLK_7: case SDLK_8: case SDLK_9: {
            std::uint64_t new_num = static_cast<std::uint64_t>(sel.p32())*10+static_cast<std::uint64_t>(key-SDLK_0);
            if(std::in_range<std::uint32_t>(new_num)){
                sel.p32() = static_cast<std::uint32_t>(new_num);
            }else{
                using namespace std::chrono_literals;
                toast.reset(u8"Overflow!"s);
            }
            return true;
        }
    }
    return false;
}
static bbe::Function& new_fn(bbe::ProjectEntitiesPool& pep){
    const bbe::TypeInfo& b_uint32{pep.types()[bbe::T_UINT32]};
    bbe::Function& fn = pep.functions().emplace(bbe::FunctionSignature{b_uint32,{b_uint32}});
    fn.cname() = cppp::format<u8"fn{}"_ts>(fn.index());
    return fn;
}
static bool keydown(sfe::Toast& toast,sfe::Project& proj,sfe::Window& w,const sfe::NodeKeyConfig& kc,sfe::Keypress ke){
    sfe::CodeEntry& ed = w.code();
    if(kc.handle(ed,ke)) return true;
    if(!ke.modless()) return false;
    sfe::MutableVisualNodeReference sel = ed.cursor().selected();
    switch(sel.type()){
        case sfe::VisualNodeType::A: {
            if(ke.key() == SDLK_COMMA){
                if(sfe::MutableVisualNodeReference sel2=ed.cursor().selected2();sel2.type() == sfe::VisualNodeType::A && bbe::nchld_of(sel2.a().get().type()) == bbe::VARIABLE){
                    std::size_t indx = ed.cursor().index_of_selection();
                    bool aft = ed.cursor().is_after();
                    sel2.a().insert(cppp::assume_cast<std::uint32_t>(indx+aft),bbe::NodeType::NTYPE);
                    ed.cursor().next_sibling();
                    break;
                }
            }
            switch(sel.a().get().type()){
                using enum bbe::NodeType;
                case NTYPE:
                    if(ke.key() == SDLK_C){
                        w.start_autocomplete(sel.a());
                    }
                    break;
                case BOOL:
                    if(ke.key() == SDLK_RETURN){
                        sel.a().p32() = 1_u32-sel.a().p32();
                        return true;
                    }
                    break;
                case UINT32: case FNSYM: case COMMA: case PACKIND: case GETVAR: case HAVEVAR: case EXTERN_OR_INTRIN:
                    if(ed.cursor().is_after()){
                        if(handle_numeric(sel.a(),ke.key(),toast)) return true;
                    }
                    break;
                case OVERCALL:
                    if(ed.cursor().is_after()){
                        if(handle_numeric(sel.a(),ke.key(),toast)) return true;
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
            break;
        }
        case sfe::VisualNodeType::F: {
            sfe::FunctionVisualNode& f = sel.f();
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
            break;
        }
        case sfe::VisualNodeType::O: {
            sfe::OverloadSetVisualNode& o = sel.o();
            switch(ke.key()){
                case SDLK_BACKSPACE:
                    ed.cursor().leave();
                    ed.cursor().selected().p().eraseo(o.get());
                    break;
                case SDLK_RETURN: {
                    o.addf(new_fn(proj.entities()));
                    break;
                }
            }
            break;
        }
        case sfe::VisualNodeType::P:
            switch(ke.key()){
                case SDLK_RETURN: {
                    bbe::OverloadSet& os = proj.entities().overloads().emplace();
                    os.add(new_fn(proj.entities()));
                    proj.names().name_overload_set(os.index(),{u8"_unnamed"s,new_chroma()});
                    ed.root().addo(os);
                    break;
                }
            }
            break;
        case sfe::VisualNodeType::T: {
            sfe::TypeVisualNode& t = sel.t();
            if(ke.key() == SDLK_COMMA){
                if(sfe::MutableVisualNodeReference sel2=ed.cursor().selected2();sel2.type() == sfe::VisualNodeType::T && bbe::nchld_of(sel2.a().get().type()) == bbe::VARIABLE){
                    std::size_t indx = ed.cursor().index_of_selection();
                    bool aft = ed.cursor().is_after();
                    sel2.a().insert(cppp::assume_cast<std::uint32_t>(indx+aft),bbe::NodeType::NTYPE);
                    ed.cursor().next_sibling();
                    break;
                }
            }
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
                                    toast.reset(u8"Not a dtype!"s);
                                }
                            }else{
                                using namespace std::chrono_literals;
                                toast.reset(u8"Overflow!"s);
                            }
                            return true;
                        }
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
    sfe::NodeKeyConfig kc;
    kc.register_can({sfe::KeyModifiers::SHIFT,SDLK_9},{bbe::NodeType::CALL,0,2});
    kc.register_can(SDLK_SEMICOLON,{bbe::NodeType::COMMA,0,2});
    kc.register_can(SDLK_LEFTBRACKET,{bbe::NodeType::PACKIND,0,1});
    kc.register_can({sfe::KeyModifiers::SHIFT,SDLK_8},{bbe::NodeType::DEREF,0,1});
    kc.register_can({sfe::KeyModifiers::SHIFT,SDLK_7},{bbe::NodeType::ADDROF,0,1});
    kc.register_can({sfe::KeyModifiers::SHIFT,SDLK_SLASH},{bbe::NodeType::FORK,0,3});
    
    kc.register_lan(SDLK_A,{bbe::NodeType::ARG,0,0});
    kc.register_lan(SDLK_E,{bbe::NodeType::BOOL,0,0});
    kc.register_lan(SDLK_D,{bbe::NodeType::UINT32,0,0});
    kc.register_lan(SDLK_S,{bbe::NodeType::SINT32,0,0});
    kc.register_lan(SDLK_F,{bbe::NodeType::FNSYM,0,0});
    kc.register_lan(SDLK_V,{bbe::NodeType::GETVAR,0,0});
    kc.register_lan(SDLK_L,{bbe::NodeType::HAVEVAR,0,2});
    kc.register_lan(SDLK_Q,{bbe::NodeType::EXTERN_OR_INTRIN,0,0});
    kc.register_lan({sfe::KeyModifiers::SHIFT,SDLK_Q},{bbe::NodeType::EXTERN_OR_INTRIN,bbe::Function::INTR_EXTERN,0});
    kc.register_lan({sfe::KeyModifiers::SHIFT,SDLK_LEFTBRACKET},{bbe::NodeType::PACK,0,1});
    
    kc.register_dtn(SDLK_E,bbe::T_BOOL);
    kc.register_dtn(SDLK_D,bbe::T_UINT32);
    kc.register_dtn(SDLK_S,bbe::T_INT32);
    kc.register_ctn({sfe::KeyModifiers::SHIFT,SDLK_9},{sfe::MTSCompoundTypeCategory::PACK,1});
    kc.register_ctn(SDLK_P,{sfe::MTSCompoundTypeCategory::POINTER,1});
    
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
    
    ed.add_command(SDLK_F1,sfe::commands::open_command_palette);
    ed.add_command(u8"rename selection"s,SDLK_F2,sfe::commands::rename_selection);
    ed.add_command(u8"change function cname"s,{sfe::KeyModifiers::CTRL,SDLK_F2},sfe::commands::re_cname_selection);
    ed.add_command(u8"recolor"s,SDLK_F3,sfe::commands::recolor_selection);
    ed.add_command(u8"save"s,{sfe::KeyModifiers::CTRL,SDLK_S},sfe::commands::save);
    ed.add_command(u8"open"s,{sfe::KeyModifiers::CTRL,SDLK_O},sfe::commands::load);
    ed.add_command({sfe::KeyModifiers::CTRL,SDLK_UP},sfe::commands::adjcup);
    ed.add_command({sfe::KeyModifiers::CTRL,SDLK_DOWN},sfe::commands::adjcdown);
    ed.add_command(u8"reset cursor"s,SDLK_F8,sfe::commands::reset_cursor);
    ed.add_command(u8"inline function"s,sfe::commands::inline_function);
    ed.add_command(u8"garbage collect type database"s,    
    #ifdef SFE_ENABLE_ACHIEVEMENTS
        {sfe::commands::gc,&adb}
    #else
        sfe::commands::gc
    #endif
    );
    ed.add_command(u8"exit"s,sfe::commands::quit);
    ed.add_command(u8"debug selection"s,SDLK_F7,sfe::commands::debug_selection);
    ed.add_command(u8"compile code for x86"s,SDLK_F6,sfe::commands::compile_and_run);
    ed.add_command(u8"interpret code"s,SDLK_F5,sfe::commands::interpret);
    
    const float SCROLL_SENSITIVITY = 1.0f;
    const float ZOOM_SENSITIVITY = 0.3f;
    const float MIN_ZOOM = 0.05f;
    float y_scroll = 0.0f;
    SDL_Cursor* arrow = SDL_GetDefaultCursor();
    std::unique_ptr<SDL_Cursor,cppp::static_functor<SDL_DestroyCursor>> hold{SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE)};
    while(true){
        ed.adc().unrequest_drag();
        const bool* keys = SDL_GetKeyboardState(nullptr);
        for(const auto& e : sgl::events()){
            switch(e.type){
                case SDL_EVENT_QUIT: goto cleanup;
                case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                    glViewport(0,0,e.window.data1,e.window.data2);
                    break;
                case SDL_EVENT_WINDOW_RESIZED:
                    ed.graphics_context().update_window(cppp::fvec2(cppp::ivec2(e.window.data1,e.window.data2))/ed.system_window().display_scale());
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
                    if(ed.is_textbox_open() || ed.color_picker().is_open() || !keydown(ed.toast(),proj,ed,kc,kp)){
                        ed.keydown(kp);
                    }
                    proj.errors().clear();
                    for(auto& f : proj.entities().functions()){
                        if(!f.is_intrin()){
                            f.recalculate_types(proj.entities(),proj.errors());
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
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if(!ed.adc().held()){
                        ed.adc().request_drag();
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if(ed.adc().held()){
                        ed.adc().drop();
                        SDL_SetCursor(arrow);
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
        bool wants_drag = ed.adc().drag_requested();
        ed.render_code(y_scroll,keys[SDL_SCANCODE_LALT]);
        if(wants_drag && ed.adc().held()){
            SDL_SetCursor(hold.get());
        }
        if(ed.toast().alive()){
            ed.graphics_context().draw_text(ed.toast().message(),{10.0f,10.0f+ed.graphics_context().ascender()*0.6f},0.6f,{1.0f,0.0f,0.0f});
        }
        if(ed.code().cursor().selected().type() == sfe::VisualNodeType::A){
            const bbe::ASTNode& an = ed.code().cursor().selected().a().get();
            constexpr static float DIAG_TEXT_SCALE = 0.65f;
            float winheight_f = ed.graphics_context().cmap().win_size().y();
            float y = winheight_f * 0.75f + ed.graphics_context().ascender()*DIAG_TEXT_SCALE;
            for(const auto& em : proj.errors().query(&an)){
                ed.graphics_context().draw_text(em.reason(),{10.0f,y},DIAG_TEXT_SCALE,{1.0f,0.0f,0.0f});
            }
            bbe::type_id rt = an.result_type();
            ed.graphics_context().draw_text(rt==bbe::T_ERROR?u8"error-type"s:proj.names().display_type_name(proj.entities().types()[rt]),{10.0f,winheight_f-8.0f+ed.graphics_context().descender()*DIAG_TEXT_SCALE},DIAG_TEXT_SCALE,coltype(rt,proj.entities().types()));
        }
        SDL_GetMouseState(&ed.adc().position().x(),&ed.adc().position().y());
        ed.adc().position() /= SDL_GetWindowDisplayScale(ed.system_window().native_handle());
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
