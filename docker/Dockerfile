FROM docker.io/library/debian:stable-slim

# Gather Unix dependencies
RUN dpkg --add-architecture i386
RUN apt-get update -y
RUN apt-get install git unzip wget wine wine32 wine64 -y

# Set up the wineprefix
RUN wine wineboot

# Gather and set up build dependencies (MSVC 6.00 and CMake for Windows)
RUN git clone https://github.com/isledecomp/MSVC600-8168 ~/.wine/drive_c/msvc
# VC6 LINK.EXE orders its /OPT:ICF candidates with msvcrt qsort, which is unstable: which copy of a folded
# function survives depends on the qsort algorithm. Wine's builtin msvcrt qsort is a different algorithm from
# the VC6 CRT one, so LINK.EXE (only) loads the MSVC6 debug CRT, built from the same VC98/CRT/SRC/QSORT.C, as
# its msvcrt.dll (registry override in entrypoint.sh). CL/C1XX/C2 keep Wine's builtin msvcrt.
RUN cp ~/.wine/drive_c/msvc/VC98/DEBUG/MSVCRTD.DLL ~/.wine/drive_c/msvc/VC98/Bin/msvcrt.dll
RUN wget https://github.com/Kitware/CMake/releases/download/v3.26.6/cmake-3.26.6-windows-i386.zip
RUN unzip cmake-3.26.6-windows-i386.zip -d ~/.wine/drive_c
RUN mv ~/.wine/drive_c/cmake-3.26.6-windows-i386 ~/.wine/drive_c/cmake
RUN rm cmake-3.26.6-windows-i386.zip

# Set up entrypoint script to perform the build
COPY entrypoint.sh entrypoint.sh
RUN chmod +x entrypoint.sh
ENTRYPOINT [ "/bin/bash", "./entrypoint.sh" ]
