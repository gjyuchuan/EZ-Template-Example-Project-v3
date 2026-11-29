# V5RC Override: PATH.JERRYIO to EZ-Template Guide

This guide shows you how to visually map out your **V5RC Override** autonomous routine on **[PATH.JERRYIO](https://jerryio.com)** and turn those lines and curves into working **PROS EZ-Template** code. Instead of guessing how many inches to drive or degrees to turn on the real field, you can plan your robot's exact starting spot, drives, swings, grabs, and drops on screen first—then copy the numbers straight into your code.

---

## 1. Set Up PATH.JERRYIO & the Override Field
1. Open **[https://path.jerryio.com/](https://path.jerryio.com/)** in your browser.
2. Click **File > Preferences** (or press `Ctrl + ,`), turn **Enable Experimental Features** ON, and **refresh your browser tab**.
3. On the right-hand **Configuration** panel:
   * Set **Format** to **Rigid Code Gen**.
   * Set **Unit of Length** to **Inch**.
   * Under **Field & Coordinate**, select **V5RC 2027 - Override**.
   * Under **Robot Visualize**, enter your robot's **Width** and **Height** in inches and check **Visible** so you can see your bot's exact size on the field.

---

## 2. Map Out Your Override Autonomous Path
1. **Set Your Start:** Place your first control point where your robot starts on the field. Check the purple arrow on that dot so it faces the exact direction your robot starts.
2. **Drive to Game Piece (Straight Line):** **Right-click** right in front of the game piece you want to grab. Right-clicking creates a straight line (point turn + straight drive).
3. **Curve Around Obstacles (Swing):** **Left-click** if you want your robot to smoothly arc around a field element instead of stopping to turn. *(Keep left-click curves as simple, tight single arcs—not S-bends).*
4. **Grab & Drop Actions:**
   * **Right-click** at the exact spot where you want to intake/grab a piece or score/drop into a goal.
   * **Tip:** Add a **Keyframe / Event Marker** (or leave a quick note) at those points so you know where to add your intake or pneumatic code later.
   * To **back away** from a goal after dropping, place your next point behind the robot and mark that segment as reverse.

---

## 3. Convert Your Path to EZ-Template Code
1. Click **File > Copy Code** (or **Download As**) to get your generated **distances**, **turn angles**, and **curve headings**.
2. Open **VS Code (PROS)**, open `src/autons.cpp`, and convert each piece of your path into EZ-Template commands:

| Path Action | EZ-Template Command (v3.x) | How to Fill In the Numbers |
| :--- | :--- | :--- |
| **Turn to Face Next Point** | `chassis.pid_turn_set(angle, 90);`<br>`chassis.pid_wait();` | Use the **absolute turn angle** shown for that corner. |
| **Drive Forward / Backward** | `chassis.pid_drive_set(dist, 110);`<br>`chassis.pid_wait();` | Use the **distance** (inches). Put a `-` in front to drive backward. |
| **Smooth Curve (Left-Click)** | `chassis.pid_swing_set(ez::LEFT_SWING, angle, 90);`<br>`chassis.pid_wait();` | Use `LEFT_SWING` when curving right, or `RIGHT_SWING` when curving left, plus the curve's **absolute end angle**. |
| **Grab / Drop Game Piece** | `intake.move(127);` *(or piston `.set_value(true);`)*<br>`pros::delay(300);` | Paste your own subsystem command at the spot where you stopped to grab or score. |

---

## 4. Quick Checklist Before Testing on the Field
* **Use Absolute Angles & Zero Your Start:** Always use **absolute headings** (`pid_turn_set`) so small turn errors don't stack up. Remember that EZ-Template treats your starting angle as `0°`—if your robot starts facing `90°` on PATH.JERRYIO, subtract `90` from every angle in your code.
* **Watch Your Wall Clearance:** Make sure the **Robot Visualize** box never hits the field walls or center structure when you drag your points around.
* **Start Slow:** Test your autonomous at lower speeds (`70–90`) first, then bump up to `110–127` once every turn and grab lines up!
