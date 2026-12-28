#pragma once
#include<bbe/project_entity_pool.hpp>
#include"name.hpp"
namespace sfe{
    class Project{
        bbe::ProjectEntitiesPool decl;
        bbe::ErrorDatabase edb;
        NameDatabase name;
        public:
            Project() = default;
            const bbe::ProjectEntitiesPool& entities() const{
                return decl;
            }
            bbe::ProjectEntitiesPool& entities(){
                return decl;
            }
            const bbe::ErrorDatabase& errors() const{
                return edb;
            }
            bbe::ErrorDatabase& errors(){
                return edb;
            }
            const NameDatabase& names() const{
                return name;
            }
            NameDatabase& names(){
                return name;
            }
    };
}
