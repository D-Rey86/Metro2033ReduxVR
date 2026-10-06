#pragma once
namespace LighterVisual {
struct Input {
    bool previous=false,owns=false;
    bool Update(bool grip,bool allowed,bool out,bool journal,bool touching,bool body) {
        const bool pressed=grip&&!previous;previous=grip;
        if(!grip||!allowed)owns=false;
        if(allowed&&pressed&&!journal&&((out&&body)||(!out&&touching)))owns=true;
        return allowed&&pressed&&owns;
    }
};
}
