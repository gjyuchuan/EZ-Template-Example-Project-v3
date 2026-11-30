# PROS & EZ-Template Guide

## 1. Chassis Movement
*Always follow movement commands with `chassis.pid_wait();` so the robot finishes moving before running the next line.*

* **Drive forward/backward:**
  ```cpp
  chassis.pid_drive_set(distance_inches, speed_0_to_127, false, true);
  chassis.pid_wait(); // Wait until robot finishes driving
  ```

* **Turn in place:**
  ```cpp
  chassis.pid_turn_set(angle_degrees, speed_0_to_127, false);
  chassis.pid_wait(); // Wait until robot finishes turning
  ```

* **Swing turn (locks one side, swings the other):**
  ```cpp
  chassis.pid_swing_set(ez::e_swing::LEFT_SWING, angle_deg, speed, 0, false);
  chassis.pid_wait();
  ```

---

## 2. Subsystem Motors & Mechanisms

* **Lift (DR4B):**
  ```cpp
  lift.set_brake_modes(pros::E_MOTOR_BRAKE_HOLD); // Locks position when stopped
  lift.move(speed);                               // Positive = lift up, Negative = lower down
  pros::delay(time_ms);                           // Keep moving for X milliseconds
  lift.move(0);                                   // Stop the lift motor
  ```

* **Claw / Grabber (`clawB`):**
  ```cpp
  clawB.move(speed); // Positive/Negative to grip or release pins
  ```

* **Spin Roller / Intake (`spin`):**
  ```cpp
  spin.move(speed);  // Spins to pull in or push out items/pins
  ```

* **Toggle Mechanism:**
  ```cpp
  toggle.move(speed);
  pros::delay(ms);
  toggle.move(0);
  ```

---

## 3. Timing & Multitasking (Running Actions at the Same Time)

* **Pause code execution:**
  ```cpp
  pros::delay(milliseconds);
  ```

* **Background Task (e.g., lifting while driving at the same time):**
  ```cpp
  pros::Task([]{
    lift.move(64);
    pros::delay(500);
    lift.move(0);
    return 0;
  });
  ```