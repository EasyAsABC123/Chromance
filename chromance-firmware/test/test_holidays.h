#pragma once

#include "test_auto_resume.h"

void test_holidays()
{
    TEST_CASE("Inclusive local holiday windows and Christmas priority across New Year");
    TEST_ASSERT(holidayForDate(1, 30, 14) == Holiday::None);
    TEST_ASSERT(holidayForDate(1, 31, 14) == Holiday::Valentine);
    TEST_ASSERT(holidayForDate(2, 14, 7) == Holiday::Valentine);
    TEST_ASSERT(holidayForDate(2, 15, 14) == Holiday::None);
    TEST_ASSERT(holidayForDate(6, 26, 7) == Holiday::None);
    TEST_ASSERT(holidayForDate(6, 27, 7) == Holiday::Independence);
    TEST_ASSERT(holidayForDate(7, 4, 7) == Holiday::Independence);
    TEST_ASSERT(holidayForDate(10, 21, 10) == Holiday::Halloween);
    TEST_ASSERT(holidayForDate(11, 1, 14) == Holiday::None);
    TEST_ASSERT(holidayForDate(12, 10, 14) == Holiday::None);
    TEST_ASSERT(holidayForDate(12, 11, 14) == Holiday::Christmas);
    TEST_ASSERT(holidayForDate(12, 25, 14) == Holiday::Christmas);
    TEST_ASSERT(holidayForDate(12, 26, 7) == Holiday::NewYear);
    TEST_ASSERT(holidayForDate(1, 1, 7) == Holiday::NewYear);
    TEST_ASSERT(holidayForDate(1, 2, 14) == Holiday::None);

    TEST_CASE("Event mode respects manual play, saved settings and disabled effects");
    AutoResumeTest::SavedMockConfig preserveConfig;
    AutoResumeTest::Fixture f;
    auto &controller = f.controller;
    auto tick = [&]() {
        ArduinoMock::advanceMillis(2100);
        controller.update();
        return controller.getCurrentAnimation();
    };
    TEST_ASSERT(f.config.getEventLeadDays() == 0);
    JsonDocument doc;
    JsonObject settings = doc.to<JsonObject>();
    settings["eventLeadDays"] = 14;
    f.config.deserialize(settings);
    Configuration loaded;
    loaded.load();
    TEST_ASSERT(loaded.getEventLeadDays() == 14);
    settings["eventLeadDays"] = 6;
    f.config.deserialize(settings);
    TEST_ASSERT(f.config.getEventLeadDays() == 14);
    TEST_ASSERT(controller.getAnimation(tick())->holiday() == Holiday::None);
    controller.setLocalDate(12, 17);
    TEST_ASSERT(tick() == f.id("Candy Cane"));
    controller.setAutoSwitching(false);
    controller.changeAnimation(f.id("Ghost Lights"));
    TEST_ASSERT(tick() == f.id("Ghost Lights"));
    controller.setAutoSwitching(true);
    TEST_ASSERT(tick() == f.id("Candy Cane"));
    controller.setLocalDate(12, 26);
    TEST_ASSERT(tick() == f.id("Midnight Sparks"));
    controller.setLocalDate(1, 2);
    TEST_ASSERT(controller.getAnimation(tick())->holiday() == Holiday::None);
    f.enableOnly(f.id("Aurora"));
    controller.startAnimation(f.id("Aurora"));
    controller.setLocalDate(10, 31);
    TEST_ASSERT(tick() == f.id("Aurora"));
    f.enableOnly(f.id("Ghost Lights"));
    TEST_ASSERT(tick() == f.id("Ghost Lights"));
    settings["eventLeadDays"] = 0;
    f.config.deserialize(settings);
    TEST_ASSERT(tick() == 255);
}
