#pragma once

#include "EZ-Template/api.hpp"
#include "api.h"

extern Drive chassis;

// Your motors, sensors, etc. should go here.  Below are examples

// inline pros::Motor intake(1);
// inline pros::adi::DigitalIn limit_switch('A');
// Individual Motors
inline pros::Motor intake_motor(3, pros::MotorGears::blue, pros::MotorUnits::degrees);
inline pros::Motor toggle(16, pros::MotorGears::blue, pros::MotorUnits::degrees);
inline pros::Motor liftL(12, pros::MotorGears::blue, pros::MotorUnits::degrees);
inline pros::Motor liftR(-20, pros::MotorGears::blue, pros::MotorUnits::degrees); // Negative port replaces 'true'

inline pros::Motor clawL(18);
inline pros::Motor clawR(-17);
inline pros::Motor clawB(15, pros::MotorGears::blue, pros::MotorUnits::degrees);
inline pros::Motor gps(-9, pros::MotorGears::blue, pros::MotorUnits::degrees); // Negative port replaces 'true'
inline pros::Distance claw_sensor(5);
inline pros::Distance front_sensor(13);
inline pros::Distance left_sensor(14);
namespace ClawBAction {
  constexpr int32_t Close = -120;
  constexpr int32_t Open = 127;
  constexpr int32_t AutonRelease = 100;
};
// Commented-out Drive Motors (Note: EZ-Template handles drive motors inside its Drive constructor)
// inline pros::Motor driveRF(-8, pros::MotorGears::blue, pros::MotorUnits::degrees);
// inline pros::Motor driveRB(-7, pros::MotorGears::blue, pros::MotorUnits::degrees);
// inline pros::Motor DriveLF(-1, pros::MotorGears::blue, pros::MotorUnits::degrees);
// inline pros::Motor driveLB(-2, pros::MotorGears::blue, pros::MotorUnits::degrees);

// Motor Groups (PROS 4 uses pros::MotorGroup and takes port numbers directly)
inline pros::MotorGroup lift({12, -20});
inline pros::MotorGroup spin({18, -17});
// inline pros::MotorGroup drive({-8, -7, -1, -2});

// Declare your helper functions
void grab_pin(bool auto_drive=true, int detect_mm = 60, int max_time_ms = 2000);
void release_pin(double backup_in = 12.0, double turn_deg = 0.0, int delay_ms = 150);
void flip_toggle();
void goal_drive(int stop_distance_mm = 100, int max_time_ms = 1500);
void lift_pin(int level);