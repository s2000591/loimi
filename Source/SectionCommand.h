// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Tracker.h"
namespace loimi::tracker {
// Internal command, independent of the window, keyboard and scripting language.
// Resolve all indices against the current document before touching media.
struct SectionCommand {
    enum class Kind {insert,copy,erase,left,right,repeat};
    Kind kind;
    int first,last,source=-1;
    Grid::Plan prepare(const Grid& g)const{
        if(source < -1 || source>=int(g.order.size()))return {};
        if(source>=0&&(kind!=Kind::repeat||first!=last))return {};
        auto p=g.plan(first,last,static_cast<int>(kind));
        if(source>=0&&!p.source.empty())p.source[p.target]=source;
        return p;
    }
};
}
