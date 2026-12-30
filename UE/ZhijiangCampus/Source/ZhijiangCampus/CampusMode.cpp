#include "CampusMode.h"
#include "CampusGuide.h"
#include "CampusHud.h"
#include "CampusWalker.h"

ACampusMode::ACampusMode()
{
    DefaultPawnClass = ACampusWalker::StaticClass();
    PlayerControllerClass = ACampusGuide::StaticClass();
    HUDClass = ACampusHud::StaticClass();
}


