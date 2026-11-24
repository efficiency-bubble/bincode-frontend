#include<sfe/keys.hpp>
#include<sfe/uitree.hpp>
#include<sfe/editor.hpp>
namespace sfe{
    static void asteal_lhs(ASTVisualNode& outervn,bbe::ASTNode&& node){
        ASTVisualNode oldvn{std::move(outervn)};
        bbe::ASTNode& outeran = oldvn.modify().release();
        bbe::ASTNode oldan{std::exchange(outeran,std::move(node))};
        outeran.children()[0_u32].initialize(std::move(oldan));
        oldvn.moved(outeran.children()[0_u32]);
        outervn.repoint_reusing_first_child(outeran,std::move(oldvn));
    }
    static void builtin_n_ary_a(ASTVisualNode& sel,ANodeProperties aprop,CodeEntry& ed){
        bool second = (aprop.arity > 1) && (sel.get().type() != bbe::NodeType::NTYPE);
        asteal_lhs(sel,{aprop.nt,aprop.prim,aprop.arity,bbe::null_initialize});
        ed.cursor().enter(second,false);
    }
    static void tsteal_lhs(TypeVisualNode& outervn,MTSCompoundTypeCategory cat){
        TypeVisualNode oldvn{std::exchange(outervn,cat)};
        outervn.ctappend(std::move(oldvn));
    }
    static void builtin_n_ary_t(TypeVisualNode& sel,CodeEntry& ed,CTNodeProperties tprop){
        bool second = (tprop.arity > 1uz) && !sel.is_dtblank();
        tsteal_lhs(sel,tprop.cat);
        while(--tprop.arity) sel.ctappend(vn_from_dt);
        ed.cursor().enter(second,false);
    }
    bool NodeKeyConfig::handle(CodeEntry& e,Keypress k) const{
        switch(e.cursor().selected().type()){
            case VisualNodeType::A: {
                ASTVisualNode& a = e.cursor().selected().a();
                if(a.get().type() == bbe::NodeType::NTYPE){
                    if(auto it=lanodes.find(k);it!=lanodes.end()){
                        if(it->second.arity){
                            a.update_fromnone({it->second.nt,it->second.prim,it->second.arity,bbe::null_initialize});
                            e.cursor().enter(0,false);
                        }else{
                            a.update_fromnone({it->second.nt,it->second.prim});
                            e.cursor().set_after(true);
                        }
                        return true;
                    }
                }
                if(auto it=canodes.find(k);it!=canodes.end()){
                    builtin_n_ary_a(a,it->second,e);
                    return true;
                }
                break;
            }
            case VisualNodeType::T: {
                TypeVisualNode& t = e.cursor().selected().t();
                if(t.is_dtblank()){
                    if(auto it=dtnodes.find(k);it!=dtnodes.end()){
                        t.dtset(e.proj().types()[it->second]);
                        e.cursor().set_after(true);
                        return true;
                    }
                }
                if(auto it=ctnodes.find(k);it!=ctnodes.end()){
                    builtin_n_ary_t(t,e,it->second);
                    return true;
                }
                break;
            }
            default:;
        }
        return false;
    }
}
