#pragma once

namespace bw::tv {
// UIKit can retain a connected scene after its presentation has ended.
// A temporary interruption (e.g. Control Center) is not a new connection.
struct DisplayRoute {
    bool presented=false,localOnly=false,restorePending=false;
    void connected(){presented=localOnly=false;}
    void foreground(){presented=true;}
    void background(){presented=false;}
    void playHere(){localOnly=true;}

    enum class Action { Wait, Return, Restore, Attach };
    Action next(bool pad,bool phoneReady,bool visibleExternal) const {
        const bool useTV=presented && !localOnly && visibleExternal;
        if(pad && !useTV)return Action::Return;
        if(!phoneReady)return Action::Wait;
        if(restorePending)return Action::Restore;
        if(!pad && useTV)return Action::Attach;
        return Action::Wait;
    }
};
}
