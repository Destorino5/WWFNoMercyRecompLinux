#pragma once
#include "display.h"
namespace Rml { class Context; }
union SDL_Event;
namespace megamix::screens {
bool libraryOpen();
bool handle(const SDL_Event& event);
bool update(Rml::Context* context, bool inGame, bool paused);
void dispose();
}
