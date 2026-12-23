#pragma once
#include"palette.hpp"
#include"project.hpp"
#include"editor.hpp"
#include<ranges>
namespace sfe{
    class FunctionAutocompleteState : public std::ranges::view_interface<FunctionAutocompleteState>{
        const sfe::Project* proj;
        ASTVisualNode* an;
        public:
            FunctionAutocompleteState(const sfe::Project& p) : proj(&p){}
            class iterator;
            class entry_type{
                bbe::over_id fid;
                friend iterator;
                friend FunctionAutocompleteState;
                entry_type(bbe::over_id id) : fid(id){}
            };
            class iterator{
                bbe::EntityPool<bbe::Function>::const_iterator it;
                friend FunctionAutocompleteState;
                iterator(bbe::EntityPool<bbe::Function>::const_iterator i) : it(i){}
                public:
                    iterator() = default;
                    using difference_type = std::ptrdiff_t;
                    using value_type = entry_type;
                    friend bool operator==(iterator lhs,iterator rhs){
                        return lhs.it == rhs.it;
                    }
                    entry_type operator*() const{
                        return it->index();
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
                return proj->entities().functions().begin();
            }
            iterator end() const{
                return proj->entities().functions().end();
            }
            cppp::sv name(entry_type ent) const{
                return proj->names().get_overload_set_name(ent.fid).identifier();
            }
            bool matches(entry_type ent,const cppp::str& buf,std::size_t pos) const{
                return matches_after(name(ent),buf,pos);
            }
            void open(ASTVisualNode& n){
                an = &n;
            }
            static bool equals(entry_type lhs,entry_type rhs){
                return lhs.fid == rhs.fid;
            }
            static void run(entry_type ent,const Palette<FunctionAutocompleteState>& pal,Window&){
                pal.state().an->update({bbe::NodeType::OVERCALL,ent.fid});
            }
    };
    using FunctionAutocompletePalette = Palette<FunctionAutocompleteState>;
}
