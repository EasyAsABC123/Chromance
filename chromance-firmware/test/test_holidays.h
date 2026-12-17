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
    controller.startAnimation(f.id("Aurora"));
    controller.setLocalDate(12, 17);
    TEST_ASSERT(tick() == f.id("Aurora"));
    ArduinoMock::advanceMillis(Constants::RIPPLE_TIMEOUT);
    TEST_ASSERT(tick() == f.id("Candy Cane"));
    controller.setAutoSwitching(false);
    controller.changeAnimation(f.id("Ghost Lights"));
    TEST_ASSERT(tick() == f.id("Ghost Lights"));
    controller.setLocalDate(12, 18);
    controller.setAutoSwitching(true);
    TEST_ASSERT(controller.getAnimation(tick())->holiday() == Holiday::Christmas);
    controller.setLocalDate(12, 26);
    TEST_ASSERT(tick() == f.id("Midnight Sparks"));
    controller.setLocalDate(1, 2);
    TEST_ASSERT(controller.getAnimation(tick())->holiday() == Holiday::None);
    f.enableOnly(f.id("Aurora"));
    controller.startAnimation(f.id("Aurora"));
    controller.setLocalDate(10, 31);
    TEST_ASSERT(tick() == 255);
    f.enableOnly(f.id("Ghost Lights"));
    TEST_ASSERT(tick() == f.id("Ghost Lights"));
    settings["eventLeadDays"] = 0;
    f.config.deserialize(settings);
    TEST_ASSERT(tick() == 255);

    TEST_CASE("Toggle retains the chosen lead across restart");
    settings["eventLeadDays"] = 11;
    settings["eventMode"] = false;
    f.config.deserialize(settings);
    Configuration restored;
    restored.load();
    TEST_ASSERT(!restored.isEventModeEnabled());
    settings.clear();
    settings["eventMode"] = true;
    restored.deserialize(settings);
    TEST_ASSERT(restored.getEventLeadDays() == 11);

    TEST_CASE("Every holiday plays five distinct effects before repeating");
    struct Date { int month, day; Holiday event; };
    const Date dates[] = {
        {2, 7, Holiday::Valentine}, {6, 27, Holiday::Independence},
        {10, 24, Holiday::Halloween}, {12, 18, Holiday::Christmas}, {1, 1, Holiday::NewYear}
    };
    for (const auto &date : dates)
    {
        AutoResumeTest::Fixture rotation;
        rotation.config.deserialize(settings);
        auto &player = rotation.controller;
        player.setLocalDate(date.month, date.day);
        player.startAnimation(rotation.id("Aurora"));
        std::vector<byte> seen;
        for (int slot = 0; slot < 6; ++slot)
        {
            ArduinoMock::advanceMillis(slot ? Constants::RIPPLE_TIMEOUT : 2100);
            player.update();
            const byte id = player.getCurrentAnimation();
            Animation *effect = player.getAnimation(id);
            TEST_ASSERT(effect && effect->holiday() == date.event);
            if (slot == 5) { TEST_ASSERT(id == seen.front()); }
            else TEST_ASSERT(std::find(seen.begin(), seen.end(), id) == seen.end());
            seen.push_back(id);
            ArduinoMock::advanceMillis(2100);
            player.update();
            TEST_ASSERT(player.getCurrentAnimation() == id);
        }
    }

    TEST_CASE("Mixed lead gives nine full slots per ten to the holiday");
    AutoResumeTest::Fixture mixed;
    mixed.config.deserialize(settings);
    auto &player = mixed.controller;
    player.setLocalDate(10, 20);
    // A single holiday effect must retain its full slot on repeated draws.
    mixed.enableOnly(mixed.id("Aurora"));
    JsonDocument enabledDoc;
    JsonObject enabled = enabledDoc.to<JsonObject>();
    enabled["enabled"] = true;
    player.getAnimation(mixed.id("Ghost Lights"))->setConfig(enabled);
    player.recalculateAutoPulseTypes();
    for (int block = 0; block < 10; ++block)
    {
        int themed = 0;
        for (int slot = 0; slot < 10; ++slot)
        {
            for (int step = 0; step < Constants::RIPPLE_TIMEOUT / 2000; ++step)
            {
                ArduinoMock::advanceMillis(2000);
                const byte before = player.getCurrentAnimation();
                player.update();
                if (step > 0) { TEST_ASSERT(player.getCurrentAnimation() == before); }
            }
            const byte id = player.getCurrentAnimation();
            TEST_ASSERT(id == mixed.id("Ghost Lights") || id == mixed.id("Aurora"));
            if (id == mixed.id("Ghost Lights")) ++themed;
            if (slot == 0) { TEST_ASSERT(themed == 1); }
        }
        TEST_ASSERT(themed == 9);
    }
    player.startAnimation(mixed.id("Aurora"));
    player.setLocalDate(10, 31);
    ArduinoMock::advanceMillis(2100);
    player.update();
    TEST_ASSERT(player.getAnimation(player.getCurrentAnimation())->holiday() == Holiday::Halloween);
    settings["eventMode"] = false;
    mixed.config.deserialize(settings);
    ArduinoMock::advanceMillis(2100);
    player.update();
    TEST_ASSERT(player.getAnimation(player.getCurrentAnimation())->holiday() == Holiday::None);
}
