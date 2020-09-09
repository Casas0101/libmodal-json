# libmodal_json


libmodal_json is an extension of Dave Gamble's excellent cJSON library with the following helper functions to facilitate the most common JSON file operation used at ModalAI for config and calibration files. All the cJSON functions and types are included in this header and library to give the user complete low-level control.

If there isn't a helper function in the header for something you want to do, look through cJSON.h and you will find what you need!

For a tutorial on how to use this library, read through the modal_test_json.c example program.


## Build Instructions

1) prerequisite: voxl-emulator docker image

Follow the instructions here:

https://gitlab.com/voxl-public/voxl-docker


2) Launch the voxl-emulator docker and make sure this project directory is mounted inside the Docker.

```bash
~/git/libmodal_json$ voxl-docker -i voxl-emulator
bash-4.3$ ls
build.sh   clean.sh        example             ipk      LICENSE          README.md
CHANGELOG  CMakeLists.txt  install_on_voxl.sh  library  make_package.sh
```

3) Compile inside the docker

```bash
bash-4.3$ ./build.sh
```

4) Make an ipk package while still inside the docker.

```bash
~/git/libmodal_json$ ./make_ipk.sh

Package Name:  libmodal_json
version Number:  x.x.x
ar: creating libmodal_json_x.x.x.ipk

DONE
```

This will make a new libmodal_json_x.x.x.ipk file in your working directory. The name and version number came from the ipk/control/control file. If you are updating the package version, edit it there.


## Deploy to VOXL

You can now push the ipk package to the VOXL and install with opkg however you like. To do this over ADB, you may use the included helper script: install_on_voxl.sh. Do this OUTSIDE of docker as your docker image probably doesn't have usb permissions for ADB.

```bash
~/git/libmodal_json$ ./install_on_voxl.sh
pushing libmodal_pipe_x.x.x.ipk to target
searching for ADB device
adb device found
libmodal_json_x.x.x.ipk: 1 file pushed. 2.1 MB/s (51392 bytes in 0.023s)
Removing package libmodal_json from root...
Installing libmodal_json (x.x.x) on root.
Configuring libmodal_json

Done installing libmodal_json
```

