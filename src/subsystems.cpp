#include "main.h"
#include "subsystems.hpp"

void grab_pin(bool auto_drive, int detect_mm = 60, int max_time_ms = 2000) {
    // 1. Start spinning both flex wheels INWARD
    clawR.move(127);
    clawL.move(127);

    // 2. Wait until the sensor sees the pin (or time runs out)
    int timer = 0;
    while (claw_sensor.get() > detect_mm && timer < max_time_ms) {
        if (auto_drive) {
            // AUTON MODE: Robot drives forward on its own
            chassis.drive_set(55, 55);
        } else {
            // DRIVER MODE: Student keeps full steering control!
            chassis.opcontrol_arcade_standard(ez::SPLIT); // Use your team's drive mode
        }

        pros::delay(20);
        timer += 20;
    }

    // 3. Stop driving if in auton mode
    if (auto_drive) {
        chassis.drive_set(0, 0);
    }

    // 4. Pull the pin all the way in, then switch to gentle holding power
    pros::delay(250);
    clawR.move(25);
    clawL.move(25);
}

void release_pin(int stop_distance_mm = 100, double backup_in = 12.0, double turn_deg = 0.0, int delay_ms = 150, int max_time_ms = 1500) {
    // 1. Drive forward until the front sensor is close enough (e.g., 100mm)
    // Add a safety timer (1500ms) so the robot doesn't get stuck if the sensor misses
    int timer = 0;
    while (front_sensor.get() > stop_distance_mm && timer < 1500) {
        chassis.drive_set(60, 60); // Drive straight at ~half speed (out of 127)
        pros::delay(20);
        timer += 20;
    }
    chassis.drive_set(0, 0); // Stop moving

    // 2. Open claw / wait to release pin
    clawR.move(0);
    clawL.move(0);
    pros::delay(delay_ms);

    // 3. Back up
    chassis.pid_drive_set(-backup_in, 110);
    chassis.pid_wait();

    // 4. Turn (if needed)
    if (turn_deg != 0) {
        chassis.pid_turn_set(turn_deg, 90);
        chassis.pid_wait();
    }
}

void flip_toggle() {
  // to be filled in
}

bool is_pid_test_selected() {
  if (ez::as::auton_selector.Autons.empty()) return false;
  return ez::as::auton_selector.Autons[ez::as::auton_selector.auton_page_current].Name == "pid_test";
}