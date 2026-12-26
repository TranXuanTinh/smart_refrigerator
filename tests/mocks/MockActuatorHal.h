#pragma once

#include "fridge/hal/IActuatorHal.h"

#include <gmock/gmock.h>

namespace fridge::testing {

class MockActuatorHal : public hal::IActuatorHal {
public:
    MOCK_METHOD(void, setCompressor, (bool enabled), (override));
    MOCK_METHOD(void, setEvaporatorFan, (bool enabled), (override));
    MOCK_METHOD(void, setDefrostHeater, (bool enabled), (override));
    MOCK_METHOD(void, setBuzzer, (bool enabled), (override));
};

}  // namespace fridge::testing
