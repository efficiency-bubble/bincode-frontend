#pragma once
#include"editor.hpp"
namespace sfe::commands{
    void open_command_palette(Window&,cppp::sv,void*);
    void rename_selection(Window&,cppp::sv,void*);
    void re_cname_selection(Window&,cppp::sv,void*);
    void recolor_selection(Window&,cppp::sv,void*);
    void save(Window&,cppp::sv,void*);
    void load(Window&,cppp::sv,void*);
    void adjcup(Window&,cppp::sv,void*);
    void adjcdown(Window&,cppp::sv,void*);
    void gc(Window&,cppp::sv,void*);
    void reset_cursor(Window&,cppp::sv,void*);
    void inline_function(Window&,cppp::sv,void*);
    void quit(Window&,cppp::sv,void*);
    void debug_selection(Window&,cppp::sv,void*);
    void interpret(Window&,cppp::sv,void*);
    void compile_and_run(Window&,cppp::sv,void*);
}
