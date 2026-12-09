# micromouse

- STM32 robot for a 16×16 (4x4 for now) micromouse maze.
- Custom PCB, four ToF sensors, wheel encoders, and an MPU-6500.

<img src="docs/images/build-log/assembled-mouse.jpg" alt="Assembled micromouse" width="500">

## Current state

- Encoder-based forward motion and gyro turns on the STM32G491.
- Two square run tests with errors of 0.5° and 1.5° off the starting heading.

## Notes and files

- [Build log](docs/build-log.md)
- [BOM](hardware/micromouse-bom.xlsx)
- [PCB source and Gerbers](hardware/pcb/)
- [Turn test sketch](firmware/motion-control/motion-control.ino)
- [Square test video](docs/videos/build-log/square-test.mp4)

## Next steps

- ToF calibration and wall centering.
- Print and assemble the 4×4 Onshape practice maze.
