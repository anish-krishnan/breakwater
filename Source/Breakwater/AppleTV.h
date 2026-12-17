#pragma once
#include "TouchDrive.h"

namespace bw::tv {
#if defined(PLATFORM_IOS) && PLATFORM_IOS
// Game thread. Preserve the engine's input and aspect while playing locally.
bool read(Finger (&fingers)[5],double& aspect);
void show(const TouchDrive& pads,bool replay,int portrait,bool onFoot,bool canExit,bool canEnter,int mph,
          bool canSteal,bool canTalk,bool canRace,bool racing);
bool connected();
#else
inline bool read(Finger (&)[5],double&) {return false;}
inline void show(const TouchDrive&,bool,int,bool,bool,bool,int,bool,bool,bool,bool) {}
inline bool connected() {return false;}
#endif
}
