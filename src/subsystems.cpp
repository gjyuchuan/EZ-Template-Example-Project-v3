#include "main.h"
#include "subsystems.hpp"

void grab_pin(bool auto_drive, int detect_mm, int max_time_ms) {
    // 1. Wait until the sensor sees the pin (or time runs out)
    int timer = 0;
    clawB.move(ClawBAction::Open);
    pros::delay(20);
    while (timer < max_time_ms) {
        int32_t dist = claw_sensor.get();
        if (dist > 0 && dist <= detect_mm) {
            break;
        }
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

    // 2. Stop driving if in auton mode
    if (auto_drive) {
        chassis.drive_set(0, 0);
        pros::delay(20); 
    }

    // 3. Pull the pin all the way in, then switch to gentle holding power
    
    /*spin.move(127);
    pros::delay(0);*/
    //3 close onto the pin
    
    clawB.move(ClawBAction::Close);
    pros::delay(20);
}

void release_pin(double backup_in, double turn_deg, int delay_ms) {
    // 1. Open claw / wait to release pin
    clawB.move(ClawBAction::Open); 
    spin.move(-25);
    pros::delay(delay_ms);

    // 2. Back up
    chassis.pid_drive_set(-backup_in, 110);
    chassis.pid_wait();

    // 3. Turn (if needed)
    /*if (turn_deg != 0) {
        chassis.pid_turn_set(turn_deg, 90);
        chassis.pid_wait();
    } */
}

void flip_toggle() {
   toggle.move(127);
   pros::delay(500);
}


void goal_drive(int stop_distance_mm, int max_time_ms) {
    // 1. Drive forward until the front sensor is close enough (e.g., 100mm)
    // Add a safety timer (1500ms) so the robot doesn't get stuck if the sensor misses
   
    int timer = 0;
        while (front_sensor.get() > stop_distance_mm && timer < max_time_ms) {
            chassis.drive_set(60, 60); // Drive straight at ~half speed (out of 127)
            pros::delay(20);
            timer += 20;
        }
        chassis.drive_set(0, 0); // Stop moving */
        pros::delay(20); 
}

void lift_pin(int level) { //casework for auton
    switch (level) {
        case 1: //lift to base
            lift.move (127);
            pros::delay(10);
            lift.move (0);
            break;
        case 2:
            lift.move (127);
            pros::delay(20);
            lift.move(0);
            break;
        case 3:
            lift.move (127);
            pros::delay(30);
            lift.move(0);
            break;
        case 4:
            lift.move (127);
            pros::delay(40);
            lift.move(0);
            break;
        case 5:
        lift.move (127);
            pros::delay(50);
            lift.move(0);
            break;
    }
    
}

