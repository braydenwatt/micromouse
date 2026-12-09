# Micromouse Build Log & Project Journal

July 2026

## Project overview

A self-contained, battery-powered autonomous robot that maps and solves a 16×16 micromouse maze (18 cm cells, 5 cm walls).

BOM: [Micromouse BOM — FINAL v2 (ToF + MPU6500)](../hardware/micromouse-bom.xlsx) (`Old` tab)

## Design

- PCB exports (December 9, 2026) — [EasyEDA Pro project](../hardware/pcb/micromouse-2026-12-09.epro2) · [Gerber and drill files](../hardware/pcb/micromouse-gerbers-2026-12-09.zip)
- Solving reliability >> speed
- Wall sensing: ToF (VL53L1X), not IR sensing - easier choice for first build again.
- IMU: MPU-6500 (over $$$ ISM330DHCX): budget 6-axis, SPI for fast polling, used for previous projects
- MCU: STM32G491CET6, LQFP48.
- Motor driver = DRV8833C, HTSSOP-16 (not the QFN/WQFN variant): dual H-bridge, one chip drives both motors, leaded package is hand-solderable.
- Motors: Pololu HPCB 6V, 50:1, w/ encoder, side connector (#5187).
- Battery = 2S 7.4V LiPo

## Build log (dated entries)

### 2026-07-21 — Research, design decisions, and BOM complete

- Finalized decision to work on micromouse this summer as opposed to a different project
- Cont. research from data structures class in 11th grade that explored floodmaze and micromouse briefly
- Finalized BOM and part decisions:
  - ToF as opposed to IR
  - RPM of motor
  - Etc (see Design Decisions)

**Next:** order all parts *except* the PCB; start the schematic.

### 2026-08-17 — All parts placed on PCB schematic

![PCB schematic with parts placed](images/build-log/2026-08-17-pcb-schematic.png)

### 2026-08-19 — PCB netlist completed

![PCB schematic after completing the netlist](images/build-log/2026-08-19-pcb-netlist.png)

### 2026-08-20 – 2026-08-22 — PCB Layout & Routing

- Started by creating the board outline in Onshape to determine space needed for battery, motors, casing, etc. Imported the drawing into EasyEDA and created an initial footprint layout.
- Positioning everything was quite difficult the first time around and I had a lot of nets crossing over each other which led to unnecessary difficulty when trying to route the board the first time around.
- Routing the board the first time my biggest challenge was knowing where to route things to minimize crosses and vias and board space and I did a pretty bad job given it was my first time. From this session I learned how to properly wire the decoupling capacitors and pull up resistors around the MCU and other components and some best practices for power traces and then 3V3 rail. Despite this my first board layout was fairly poor and I decided to redo it.
- Second time around I moved and reoriented the MCU to the top left of the board and pins facing towards where signals needed to go which helped considerably. On this board I did a much better job of spreading out traces around the board and minimimizing the number of vias I had to use.

![PCB layout and routing, view 1](images/build-log/2026-08-22-pcb-layout-1.png)

![PCB layout and routing, view 2](images/build-log/2026-08-22-pcb-layout-2.png)

![PCB layout and routing, view 3](images/build-log/2026-08-22-pcb-layout-3.png)

### 2026-08-24 – 2026-08-25 — MMS simulator and floodfill

![MMS simulator during flood-fill work](images/build-log/2026-08-25-mms-simulator.png)

- Downloaded mms simulator and set up
- Wrote floodfill algorithm by hand in Python for learning

### 2026-09-04 — PCB Delivered & Begin Soldering

- Soldered voltage regulator and battery connector

![PCB after soldering the voltage regulator and battery connector](images/build-log/2026-09-04-voltage-regulator-and-battery-connector.jpg)

### 2026-09-08 — STM32 Soldering

- Soldered stm32, LEDs, resistors, and capacitors

![PCB after soldering the STM32 and other components](images/build-log/2026-09-08-stm32-soldering.jpg)

### 2026-09-10 — More Soldering

- Soldered ToF sensors, IMU, motor connectors, and motor driver
- Setbacks: accidentally shorted motor driver while checking continuity with the board power connected —> driver and VM trace damaged and required replacing and repair

![PCB soldering on September 10, view 1](images/build-log/2026-09-10-pcb-soldering-1.jpg)

![PCB soldering on September 10, view 2](images/build-log/2026-09-10-pcb-soldering-2.jpg)

![PCB soldering on September 10, view 3](images/build-log/2026-09-10-pcb-soldering-3.jpg)

### 2026-09-10 — Major Issue

- AMS regulator failed shorting 3v3 to main battery supply damaging all ToF sensors and replacement motor driver.
- Ordered new ToF sensors, motor driver replacement to be ordered later when I am able to wait for delivery time.

### 2026-10-18 — Ordered New Parts

- Ordered parts for a 2nd pcb through northwestern robotics club.
- [Micromouse BOM](../hardware/micromouse-bom.xlsx) (`New` tab)

### 2026-11-19 – 2026-11-20 — PCB assembly

- Mounted the MPU-6500 and four ToF sensors, then wired the motors and encoders. The motors sit in brackets bolted to the PCB.

<p>
  <img src="images/build-log/pcb-imu.jpg" width="260" alt="PCB with the MPU-6500 installed">
  <img src="images/build-log/pcb-tof.jpg" width="200" alt="Four ToF sensors and motor wiring on the bench">
  <img src="images/build-log/mounted-motors.jpg" width="200" alt="Both motors mounted to the PCB">
</p>

### 2026-12-01 — Assembled mouse

![Mouse with both wheels and the 2S LiPo installed](images/build-log/assembled-mouse.jpg)

### 2026-12-03 – 2026-12-04 — Motion control

- Got encoder-based forward movement and repeatable 90° gyro turns working on the STM32G491. I used quadrature counts to sync the motors and hardware PWM to drive them, with GPIO for active braking. The MPU-6500 runs over SPI. I calibrate gyro bias before the run and integrate the Z-axis rate for heading.

- I tried different turn profiles, braking coefficients, and gains. V2.5 uses angular-rate PI control with feedforward, predictive braking, and a limit on how quickly PWM can change. It checks when the mouse stops rotating before recording the final angle. The sketch reports results on the LEDs and can abort on a stall or button press.

- V2.5 made a smooth 90° turn in about **400 ms** with about **0.5°** measured error. Two autonomous square runs ended **0.5°** and **1.5°** off the starting heading.

[90° turn video](videos/build-log/turn-test.mp4) · [Square test video](videos/build-log/square-test.mp4) · [Single-turn test sketch](../firmware/motion-control/motion-control.ino)

### 2026-12-08 – 2026-12-09 — Practice maze

- Designed a modular 4×4 practice maze in Onshape at competition scale. I used shared variables and assembly mates for the universal posts and interchangeable wall panels. The 32 × 32 in MDF base has 25 locating holes on a 180 mm grid. I estimated $10–13 in filament at $8/kg PLA.

- CAD is done and I handed off the MDF fabrication. I still need to print the parts and check the fit.

![Onshape model of the 4×4 practice maze](images/build-log/modular-maze.png)

## Next steps

- Repeat the V2.5 turn tests and implement straight-line velocity control.
- Integrate and calibrate the wall sensors, then tune wall centering.
- Print, fit-test, and assemble the practice maze.
- Add maze mapping and flood-fill navigation.

<details>
<summary>Original build checklist</summary>


- Project chosen and scoped
- BOM complete and verified
- Parts ordered
- Schematic done
- PCB layout complete + passes DRC
- Boards ordered from JLCPCB
- Power
- MCU
- Encoders counting correctly
- Motors spinning (open-loop PWM)
- Closed-loop wheel-speed control (PID)
- Drives a straight line, stays centered
- Gyro-assisted 90° / 180° turns land accurately
- Wall sensors reading reliably
- Flood-fill search run — explores start → center
- Speed run on the known map
- Short every component and have to order new ones
- **MAZE SOLVED**

</details>

## Resources

- UKMARS (UK Micromouse & Robotics Society): [https://ukmars.org](https://ukmars.org)
- mackorone/mms micromouse simulator: [https://github.com/mackorone/mms](https://github.com/mackorone/mms)
- Reference builds: SRA-VJTI "Making Micromouse from Scratch"; Ian Hoffman's Micromouse (ToF write-up); UCI IEEE Micromouse syllabus
