# Micromouse Build Log & Project Journal

July 2026

## Project overview

A self-contained, battery-powered autonomous robot that maps and solves a 16×16 micromouse maze (18 cm cells, 5 cm walls).

BOM: [Micromouse BOM — FINAL v2 (ToF + MPU6500)](../hardware/micromouse-bom.xlsx) (`Old` tab)

## Design

- Solving reliability >> speed for first build.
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

## To-Do List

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

## Challenges

## Photos

## Resources

- UKMARS (UK Micromouse & Robotics Society): [https://ukmars.org](https://ukmars.org)
- mackorone/mms micromouse simulator: [https://github.com/mackorone/mms](https://github.com/mackorone/mms)
- Reference builds: SRA-VJTI "Making Micromouse from Scratch"; Ian Hoffman's Micromouse (ToF write-up); UCI IEEE Micromouse syllabus
