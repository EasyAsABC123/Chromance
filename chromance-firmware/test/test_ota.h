#pragma once

#include "OtaControl.h"
#include <future>

void test_ota()
{
    TEST_CASE("OTA permits dashboard reads while preventing sleep and rendering");
    OtaControl control;
    bool sleeping = false;
    bool readCompleted = false;
    std::future<bool> callback;
    const bool polled = control.poll(sleeping, [&] {
        // Mimic a WebSocket reconnect on AsyncTCP while handle is blocked.
        callback = std::async(std::launch::async, [&] {
            RuntimeLock guard;
            if (!control.busy()) sleeping = true;
            return control.busy();
        });
        readCompleted = callback.wait_for(std::chrono::seconds(1)) == std::future_status::ready;
    });
    TEST_ASSERT(polled && readCompleted);
    TEST_ASSERT(callback.get());
    TEST_ASSERT(!sleeping && !control.busy());

    TEST_CASE("Queued sleep suppresses the next OTA poll");
    sleeping = true;
    bool entered = false;
    const bool started = control.poll(sleeping, [&] { entered = true; });
    TEST_ASSERT(!started && !entered && !control.busy());
}
