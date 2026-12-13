#pragma once
// Threads let go of (a job in the background whose end nobody waits for).
//
// std::thread::detach() ends the program on the Switch: libnx has no pthread_detach (it answers
// ENOSYS) and the std::system_error it throws is not caught. FullDex 1.9 crashed that way as a DS
// battle started (the battle's state written on a thread of its own), and could with cover art
// from SteamGridDB or cloud saves that were slow to answer. There such a thread is kept here
// instead, and joined once it has finished, the next time one is started (its stack and the
// system's thread given back: a thread a battle would otherwise run out of them). Elsewhere it is
// detached as before.
#include <atomic>
#include <list>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace ThreadRelease
{
struct Kept
{
    std::thread T;
    std::shared_ptr<std::atomic<bool>> Done; // (none: a thread whose end is not known, never joined)
};
// (Never destroyed: a thread still going as the program ends is not waited for.)
inline std::mutex& Lock() { static std::mutex* m = new std::mutex(); return *m; }
inline std::list<Kept>& List() { static std::list<Kept>* l = new std::list<Kept>(); return *l; }

// The finished ones joined.
inline void Reap()
{
    std::lock_guard<std::mutex> g(Lock());
    for (auto it = List().begin(); it != List().end();)
        if (it->Done && it->Done->load())
        {
            if (it->T.joinable()) it->T.join();
            it = List().erase(it);
        }
        else ++it;
}
}

// Runs fn on a thread of its own, nobody waiting for it.
template <class F>
inline void RunInBackground(F&& fn)
{
#ifdef __SWITCH__
    ThreadRelease::Reap();
    auto done = std::make_shared<std::atomic<bool>>(false);
    std::thread t([f = std::forward<F>(fn), done]() mutable { f(); done->store(true); });
    std::lock_guard<std::mutex> g(ThreadRelease::Lock());
    ThreadRelease::List().push_back({ std::move(t), done });
#else
    std::thread(std::forward<F>(fn)).detach();
#endif
}

// A thread that was to be waited for, let go of (it took too long).
inline void ReleaseThread(std::thread& t)
{
    if (!t.joinable()) return;
#ifdef __SWITCH__
    std::lock_guard<std::mutex> g(ThreadRelease::Lock());
    ThreadRelease::List().push_back({ std::move(t), nullptr });
#else
    t.detach();
#endif
}
