#!/bin/sh
sshpass -p new0101sp_ scp ../build-walls-Venus_Camera_Qt5_9_4_xilinx_arm-Release/walls sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/tndClient/app/app
sshpass -p new0101sp_ scp ../src/libs/algo/xilinx/libalgo.so.1.0.0 sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/tndClient/app/app
sshpass -p new0101sp_ scp ./ver.txt sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/tndClient/app

sshpass -p new0101sp_ scp ../build-walls-Venus_Camera_Qt5_9_4_xilinx_arm-Release/walls sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/wallsClient/app/app
sshpass -p new0101sp_ scp ../src/libs/algo/xilinx/libalgo.so.1.0.0 sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/wallsClient/app/app
sshpass -p new0101sp_ scp ./ver.txt sproot@192.168.1.86:/mnt/ftpsite/venus_image/venusApps/wallsClient/app


