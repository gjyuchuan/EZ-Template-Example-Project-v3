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

void release_pin(int delay_ms) {
    // 1. Open claw / wait to release pin
    clawB.move(ClawBAction::Open); 
    pros::delay(delay_ms);

    // 2. Back up
    chassis.drive_set(-90, -90);
    pros::delay(300);
    chassis.drive_set(0, 0);

    // 3. Turn (if needed)
    /*if (turn_deg != 0) {
        chassis.pid_turn_set(turn_deg, 90);
        chassis.pid_wait();
    } */
}

void flip_toggle() {
   toggle.move(127);
   lift.move(-80);
   pros::delay(600);
   toggle.move(0);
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
            lift.move(110); 
            pros::delay(300);
            lift.move(0);
            break;
        case 2:
            lift.move (110);
            pros::delay(400);
            lift.move(0);
            break;
        case 3:
            lift.move (110);
            pros::delay(500);
            lift.move(0);
            break;
        case 4:
            lift.move (110);
            pros::delay(600);
            lift.move(0);
            break;
        case 5:
        lift.move (110);
            pros::delay(700);
            lift.move(0);
            break;
    }
    
}
void lower_pin(int level) { //casework for auton
    switch (level) {
        case 1: //lower to goal
            lift.move(-110); 
            pros::delay(280);
            lift.move(0);
            break;
        case 2:
            lift.move (-110);
            pros::delay(380);
            lift.move(0);
            break;
        case 3:
            lift.move (-110);
            pros::delay(480);
            lift.move(0);
            break;
        case 4:
            lift.move (-110);
            pros::delay(580);
            lift.move(0);
            break;
        case 5:
        lift.move (-110);
            pros::delay(680);
            lift.move(0);
            break;
    }
    
}
