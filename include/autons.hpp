#pragma once

#include "EZ-Template/drive/drive.hpp"

extern Drive chassis;

extern void lRight();
extern void lLeft();
extern void hRight();
extern void hLeft();
extern void default_constants();
extern void pid_tuning_test();
extern void smart_claw_test();
extern void auton_right();
extern void auton_left();
extern void auton_skills_60s();