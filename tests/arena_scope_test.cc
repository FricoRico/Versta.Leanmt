// Regression coverage for the thread-local ArenaScope (src/Arena.cc).
// A stale active arena after a scope ends can redirect later allocations;
// these cases pin the restoration stack and per-thread isolation without
// timing, fixtures or network access.

#include <thread>

#include "leanmt_test.hh"
#include "src/Arena.hh"

using leanmt::Arena;
using leanmt::ArenaScope;
using leanmt::active_arena;

TEST("arena scope restores the previous arena through outermost exit") {
  CHECK(active_arena() == nullptr);

  Arena outer(256);
  Arena inner(256);
  {
    ArenaScope outer_scope(outer);
    CHECK(active_arena() == &outer);
    {
      ArenaScope inner_scope(inner);
      CHECK(active_arena() == &inner);
    }
    // Both arenas stay alive: inner exit must reinstate the outer arena.
    CHECK(active_arena() == &outer);
  }
  CHECK(active_arena() == nullptr);
}

TEST("arena scope is isolated per thread") {
  Arena arena(256);
  {
    ArenaScope scope(arena);
    CHECK(active_arena() == &arena);

    bool worker_saw_null = false;
    std::thread worker([&worker_saw_null] {
      worker_saw_null = active_arena() == nullptr;
    });
    // join() is the only synchronization needed; no sleeps or clocks.
    worker.join();

    CHECK(worker_saw_null);
    // The parent thread keeps its own arena after the worker exits.
    CHECK(active_arena() == &arena);
  }
  CHECK(active_arena() == nullptr);
}

int main() { return leanmt::test::run_all(); }
