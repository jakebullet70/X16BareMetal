# Runs circle-stdlib's configure without changing the file. Run it from the circle-stdlib folder,
# in the MSYS2 MINGW64 shell, with the Arm toolchain's bin first on PATH. It takes configure's
# options:
#
#   bash ../../tools/csconf.sh -r 4 -p aarch64-none-elf-
#
# configure greps g++ -v for C++ include paths that start with "/"; this Windows g++ prints "C:/".
# The copy run here also accepts a drive letter. Its cd to its own folder is dropped, so TOPDIR
# is the current folder.
script=$(sed -e 's|grep "^ /\.\*include/c++"|grep -E "^ ([A-Za-z]:)?/.*include/c[+][+]"|' \
             -e '/^cd "\${BASH_SOURCE/s/.*/:/' configure)
if ! grep -q 'A-Za-z' <<< "$script"; then echo "csconf: the sed matched nothing" >&2; exit 1; fi
bash -c "$script" configure "$@"
