#pragma once

#include "RuntimeLock.h"

// ArduinoOTA.handle() can synchronously receive an entire image. Reserve the
// renderer under the same lock used to queue sleep, then release that lock so
// the watchdog-monitored AsyncTCP task can service reads and disconnects.
class OtaControl
{
public:
    template<class Handler>
    bool poll(const bool &sleepRequested, Handler handle)
    {
        {
            RuntimeLock guard;
            if (sleepRequested) return false;
            reserved = true;
        }
        handle();
        // Successful uploads restart in handle(). Release on idle polls and
        // all error returns, including ones without an onError callback.
        {
            RuntimeLock guard;
            reserved = false;
        }
        return true;
    }

    // Caller holds RuntimeLock through the operation this check protects.
    bool busy() const { return reserved; }

private:
    bool reserved = false;
};

extern OtaControl ota;
