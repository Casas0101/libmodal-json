# libmodal_json


libmodal_json is an extension of Dave Gamble's excellent cJSON library with the following helper functions to facilitate the most common JSON file operation used at ModalAI for config and calibration files. All the cJSON functions and types are included in this header and library to give the user complete low-level control.

If there isn't a helper function in the header for something you want to do, look through cJSON.h and you will find what you need!

For a tutorial on how to use this library, read through the modal_test_json.c example program.


## Build Instructions

1) prerequisite: your own GCC of choice or the voxl-cross docker image

Follow the instructions here to build and install the voxl-cross docker image:

https://gitlab.com/voxl-public/voxl-docker


2) Launch the voxl-cross docker and make sure this project directory is mounted inside the Docker.

```bash
~/git/libmodal_json$ voxl-docker -i voxl-cross
root@silverstone:/home/user#
root@silverstone:/home/user# ls
CHANGELOG       LICENSE    build.sh  conf     install_on_voxl.sh  library          readers
CMakeLists.txt  README.md  clean.sh  example  ipk                 make_package.sh
root@silverstone:/home/user#
```

3) The build script takes one of these 4 options to set the architecture this should build for:

* `./build.sh native` Builds using whatever native gcc lives at /usr/bin/gcc
* `./build.sh 32`     Builds using the 32-bit (armv7) arm-linux-gnueabi cross-compiler that's in the voxl-cross docker
* `./build.sh 64`     Builds using the 64-bit (armv8) aarch64-gnu cross-compiler that's in the voxl-cross docker
* `./build.sh both`   Builds both 32 and 64 cross-compiled binaries. This is what's used to build the VOXL IPK packages

By default it will builds for both arm 32 and 64 if no argument is given.

```bash
bash-4.3$ ./build.sh
```

4) Make an ipk and deb package while still inside the docker. Optionally provide the "--timestamp" argument to this script to append the current date/time to the version number. This is used for nightly/dev CI builds.

```bash
~/git/libmodal_json$ ./make_package.sh

Package Name:  libmodal_json
version Number:  x.x.x
ar: creating libmodal_json_x.x.x.ipk

DONE
```

This will make a new libmodal_json_x.x.x.ipk file in your working directory. The name and version number came from the ipk/control/control file. If you are updating the package version, edit it there.

It will install whatever was built in the previous step based on your chosen compiler. For the "both" option it will install 32 and 64 bit versions of the lib, one copy of the headers, and just the 64-bit example programs.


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

