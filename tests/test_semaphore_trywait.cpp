#include "Platform.h"
#include "host.h"

#include <cassert>
#include <iostream>

namespace Host
{
bool StopRequested = false;
int LogLevel = 0;
void SaveDirty(const uint8_t*, uint32_t) {}
void GbaSaveDirty(const uint8_t*, uint32_t, void*) {}
}

int main()
{
    using namespace melonDS::Platform;
    Semaphore* s = Semaphore_Create();
    assert(s != nullptr);

    // Zero-timeout poll on an empty semaphore returns false immediately without blocking.
    assert(!Semaphore_TryWait(s, 0));
    assert(!Semaphore_TryWait(s, -1));

    // Posting two permits lets two zero-timeout polls succeed, then the third returns false.
    Semaphore_Post(s, 2);
    assert(Semaphore_TryWait(s, 0));
    assert(Semaphore_TryWait(s, 0));
    assert(!Semaphore_TryWait(s, 0));

    // Non-zero timeout path still works both empty and posted.
    assert(!Semaphore_TryWait(s, 1));
    Semaphore_Post(s, 1);
    assert(Semaphore_TryWait(s, 5));
    assert(!Semaphore_TryWait(s, 0));

    // Reset clears pending permits.
    Semaphore_Post(s, 3);
    Semaphore_Reset(s);
    assert(!Semaphore_TryWait(s, 0));

    Semaphore_Free(s);
    std::cout << "Semaphore_TryWait zero-timeout and timed paths passed.\n";
    return 0;
}
