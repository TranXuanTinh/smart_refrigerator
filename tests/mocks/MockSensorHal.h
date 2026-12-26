#pragma once

#include "fridge/hal/ISensorHal.h"

#include <gmock/gmock.h>

namespace fridge::testing {

class MockSensorHal : public hal::ISensorHal {
public:
    MOCK_METHOD(uint16_t, readAdc, (hal::AdcChannel channel), (const, override));
    MOCK_METHOD(bool, isDoorOpen, (), (const, override));
};

}  // namespace fridge::testing
