# V5RC Override: PATH.JERRYIO to EZ-Template Guide

This guide shows you how to visually map out your **V5RC Override** autonomous routine on **[PATH.JERRYIO](https://path.jerryio.com/)** and turn those lines and curves into working **PROS EZ-Template** code. Instead of guessing how many inches to drive or degrees to turn on the real field, you can plan your robot's exact starting spot, drives, swings, grabs, and drops on screen first—then copy the ready-to-run code straight into your project.

Note:  This tool can only be used for a rough outline of your path.  You still have to test out and tune the code.  It just helps you do a rough outline of your code work when you don't have access to the field or bot.
* Field may have minor differences
* Every robot can have it's slight differences in how it moves
* This code doesn't handle swings, grabs, drops or handling multi-tasking.  

---

## 1. Set Up PATH.JERRYIO & the Override Field
1. Open **[https://path.jerryio.com/](https://path.jerryio.com/)** in your browser.
2. Click **File > Preferences** (or press `Ctrl + ,`), turn **Enable Experimental Features** ON, and **refresh your browser tab**.
3. On the right-hand **Configuration** panel:
   * Set **Format** to **Rigid Code Gen**.
   * Set **Unit of Length** to **Inch**.
   * Under **Field & Coordinate**, select **V5RC 2027 - Override** or **V5RC 2027 - Override Skills** for 60s autonomous. 
   * Under **Export Settings**, set **Heading Output Type** to **Absolute**.
   * Under **Robot Visualize**, enter your robot's **Width** and **Height** in inches and check **Visible** so you can see your bot's exact size on the field.
4. **Configure Your EZ-Template Export Template:**
   * Click **EDIT TEMPLATE** under **Export Settings**, delete the default text, and paste this exact block:
     ```text
     path: `// ${name}

     ${code}
     `
     forward: `chassis.pid_drive_set(${distance}_in, 110);
     chassis.pid_wait();`
     backward: `chassis.pid_drive_set(-${distance}_in, 110);
     chassis.pid_wait();`
     turnLeft: `chassis.pid_turn_set(${heading}_deg, 90);
     chassis.pid_wait();`
     turnRight: `chassis.pid_turn_set(${heading}_deg, 90);
     chassis.pid_wait();`
     turnTo: `chassis.pid_turn_set(${heading}_deg, 90);
     chassis.pid_wait();`
     ```
   * Click **Save** (do not press `Esc` or click outside the window, as that cancels your changes).

---

## 2. Map Out Your Override Autonomous Path
1. **Set Your Start:** Place your first control point where your robot starts on the field. Select that purple waypoint circle and drag its heading indicator line (or type into the **Heading** box under **Control**) so it faces the exact direction your robot starts.
2. **Drive to Game Piece (Straight Line):** **Right-click** right in front of the game piece you want to grab. Right-clicking creates a straight line (point turn + straight drive).
3. **Curve Around Obstacles (Swing):** **Left-click** if you want your robot to smoothly arc around a field element instead of stopping to turn. *(Keep left-click curves as simple, tight single arcs—not S-bends, and note that swings must be added manually in C++).*
4. **Grab & Drop Actions:**
   * **Right-click** at the exact spot where you want to intake/grab a piece or score/drop into a goal.
   * **Tip:** Add a **Keyframe / Event Marker** (or leave a quick note) at those points so you know where to add your intake or pneumatic code later.
   * To **back away** from a goal after dropping, place your next point behind the robot and rotate that waypoint's **Heading** 180° away from the direction of travel so it generates a `backward` command.

---

## 3. Convert Your Path to EZ-Template Code
1. Click the purple **COPY CODE** button under **Export Settings** (or **File > Copy Code**) to get your generated **EZ-Template** commands.
2. Open **VS Code (PROS)**, open `src/autons.cpp`, and paste the generated code directly into your autonomous function.
3. **Set Your Starting Angle:** At the very top of your autonomous function (above the pasted code), add `chassis.drive_angle_set(...)` using your first waypoint's **Heading** from PATH.JERRYIO so `0°` on the field matches your robot's IMU:
   ```cpp
   chassis.drive_angle_set(90_deg); // Replace 90_deg with your robot's starting Heading in PATH.JERRYIO
   ```
4. **Add Subsystems & Manual Swings:** Insert or adjust any custom commands where needed:

| Path Action | EZ-Template Command (v3.x) | How to Fill In the Numbers |
| :--- | :--- | :--- |
| **Turn to Face Next Point** | `chassis.pid_turn_set(${heading}_deg, 90);`<br>`chassis.pid_wait();` | **Auto-generated** by your template using the waypoint's **absolute turn angle**. |
| **Drive Forward / Backward** | `chassis.pid_drive_set(${distance}_in, 110);`<br>`chassis.pid_wait();` | **Auto-generated** by your template in inches (with `-` in front when driving backward). |
| **Smooth Curve (Left-Click)** | `chassis.pid_swing_set(ez::LEFT_SWING, angle_deg, 90);`<br>`chassis.pid_wait();` | Manually replace curve segments with `LEFT_SWING` (curving right) or `RIGHT_SWING` (curving left), plus the curve's **absolute end angle**. |
| **Grab / Drop Game Piece** | `intake.move(127);` *(or piston `.set_value(true);`)*<br>`pros::delay(300);` | Paste your own subsystem command at the spot where you stopped to grab or score. |

---

## 4. Quick Checklist Before Testing on the Field
* **Use Absolute Angles & Sync Your Start:** Always keep **Heading Output Type** on **Absolute** so small turn errors don't stack up, and use `chassis.drive_angle_set(...)` at the start of your auton so you don't have to manually subtract your starting angle from every turn.
* **Watch Your Wall Clearance:** Make sure the **Robot Visualize** box never hits the field walls or center structure when you drag your points around.
* **Start Slow:** Test your autonomous at lower speeds (`70–90`) first, then bump up to `110–127` once every turn and grab lines up!
