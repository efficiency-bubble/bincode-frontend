#include<sfe/editor.hpp>
#include<cppp/format.hpp>
#include<cppp/int.hpp>
#include<string>
namespace sfe{
    static void cascade_forwards(UICursor& cursor){
        while(!cursor.selected().has_before() && cursor.selected().num_children()){
            cursor.enter(0);
        }
    }
    static void cascade_backwards(UICursor& cursor){
        std::size_t ci;
        while(!cursor.selected().has_after() && (ci = cursor.selected().num_children())){
            cursor.enter(ci - 1uz);
        }
    }
    void CodeEntry::navigate(bool right,bool fast){
        if(_cursor.selected().is_placeholder()) _cursor.set_after(right);
        if(right){
            if(_cursor.is_after()){
                if(!_cursor.is_nested()){
                    _cursor.set_after(false); // wrap around the outside
                    return;
                }
                if(fast){
                    std::size_t ci;
                    do  {
                        ci = _cursor.index_of_selection() + 1uz;
                        _cursor.leave();
                        if(std::size_t maxi = _cursor.selected().num_children();ci < maxi){
                            _cursor.enter(ci);
                            _cursor.set_after(false);
                            cascade_forwards(_cursor);
                            return;
                        }
                    }while(_cursor.is_nested() && !_cursor.selected().has_after());
                    // cursor is still after
                }else{
                    std::size_t ci = _cursor.index_of_selection() + 1uz;
                    _cursor.leave();
                    if(std::size_t maxi = _cursor.selected().num_children();ci < maxi){
                        _cursor.enter(ci);
                        _cursor.set_after(false);
                    }
                }
            }else if(_cursor.selected().num_children()){
                _cursor.enter(0);
                if(fast) cascade_forwards(_cursor);
            }else{
                _cursor.set_after(true);
            }
        }else{
            if(!_cursor.is_after()){
                if(!_cursor.is_nested()){
                    _cursor.set_after(true); // wrap around the outside
                    return;
                }
                if(fast){
                    std::size_t ci;
                    do{
                        ci = _cursor.index_of_selection();
                        _cursor.leave();
                        if(ci){
                            _cursor.enter(ci - 1uz);
                            _cursor.set_after(true);
                            if(fast) cascade_backwards(_cursor);
                            break;
                        }
                    }while(_cursor.is_nested() && !_cursor.selected().has_before());
                    // cursor is still before
                }else{
                    std::size_t ci = _cursor.index_of_selection();
                    _cursor.leave();
                    if(ci){
                        _cursor.enter(ci - 1uz);
                        _cursor.set_after(true);
                    }
                }
            }else if(std::size_t nc = _cursor.selected().num_children()){
                _cursor.enter(nc - 1uz);
                if(fast) cascade_backwards(_cursor);
            }else{
                _cursor.set_after(false);
            }
        }
    }
    void CodeEntry::keydown(Keypress kp){
        switch(kp.key()){
            case SDLK_LEFT:
            case SDLK_UP:
                navigate(false,false);
                break;
            case SDLK_RIGHT:
            case SDLK_DOWN:
                navigate(true,false);
                break;
            case SDLK_TAB:
                navigate(!(kp.mods()&KeyModifiers::SHIFT),true);
                break;
            case SDLK_ESCAPE:
                _cursor.home();
                break;
            case SDLK_BACKSPACE:
                switch(_cursor.selected().type()){
                    case VisualNodeType::A: {
                        const bbe::ASTNode& an = _cursor.selected().a().get();
                        if(an.type() == bbe::NodeType::NTYPE){
                            if(_cursor.selected2().type() != VisualNodeType::A){
                                break; // trying to delete an already-blank root node; do nothing
                            }
                            std::size_t ti = _cursor.index_of_selection();
                            _cursor.leave();
                            const ASTVisualNode& pavn = _cursor.selected().a();
                            if(std::size_t limit=bbe::nc_preserve_limit(pavn.get().type());pavn.get().children().size() > limit){
                                _cursor.selected().a().erase(cppp::assume_cast<std::uint32_t>(ti));
                                _cursor.set_after(true);
                                if(ti > limit){
                                    _cursor.enter(ti-1uz,true);
                                }
                            }else if(_cursor.selected().a().get().children().size() == 2uz){
                                [[assume(ti <= 1uz)]];
                                if(ti){
                                    _cursor.selected().a().promote(0_u32);
                                    _cursor.set_after(true);
                                }else{
                                    _cursor.selected().a().promote(1_u32);
                                    _cursor.set_after(false);
                                }
                            }else{
                                // can't drop down multiple nodes, just delete them
                                _cursor.selected().a().clear();
                            }
                        }else{
                            _cursor.selected().a().clear();
                        }
                        break;
                    }
                    case VisualNodeType::T:
                        if(_cursor.selected().t().type() == TypeVisualNodeType::CT){
                            _cursor.selected().t().cttodblank();
                            break;
                        }else{
                            if(_cursor.selected().t().dt()){
                                _cursor.selected().t().dtblank();
                            }else{
                                if(_cursor.selected2().type() != VisualNodeType::T){
                                    break; // trying to delete an already-blank root node; do nothing
                                }
                                std::size_t ti = _cursor.index_of_selection();
                                _cursor.leave();
                                _cursor.set_after(false);
                                if(_cursor.selected().t().ct() == MTSCompoundTypeCategory::PACK){
                                    _cursor.selected().t().cterase(ti);
                                    if(ti) _cursor.enter(ti-1uz,true);
                                }else if(_cursor.selected().t().ct() == MTSCompoundTypeCategory::FUNCTION_POINTER){
                                    [[assume(ti <= 1uz)]];
                                    _cursor.selected().t().ctpromote(1uz-ti);
                                }else{
                                    _cursor.selected().t().cttodblank();
                                }
                            }
                            break;
                        }
                    default:;
                }
                break;
        }
    }
}
