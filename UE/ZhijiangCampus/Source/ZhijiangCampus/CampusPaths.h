#pragma once

class UWorld;

namespace CampusPaths
{
    // Installs the surveyed connections in the running world, once per campus.
    void Install(UWorld* World);
}
