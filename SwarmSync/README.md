# SwarmSync

## Installing ARGoS
This section of the project uses [ARGoS](https://github.com/ilpincy/argos3). Please ensure that ARGoS is installed correctly before running this simulation.

To install ARGoS, follow the following steps:
```bash
$ git clone https://github.com/ilpincy/argos3.git argos3
$ cd argos3
$ mkdir build_simulator
$ cd build_simulator
$ cmake ../src
$ make
```
Please refer to the [official ARGoS Github page](https://github.com/ilpincy/argos3) for trouble shooting.

Another option is to use [ARGoS on docker](https://github.com/tylerferrara/argos3-docker).

## Building the Project

To build the project, follow these steps:

```bash
$ mkdir build
$ cd build
$ cmake ..
$ make
```

## Running experiments
The `/experiments` directory contains multiple experiment files, splitting by swarm size. 

To run experiment for different algorithms, go to the `/controllers` directory, change *Swarm()* under *ControlStep()* to the appropriate algorithm.  
```bash
$ cd experiments
$ argos3 -c file_name.argos
```