# SDCopy

![SDCopy reading a 1.44 MB floppy](screenshot.png)

A floppy disk imager for DOS, written in 2000 for my Computer Architecture course with
Borland C/C++ 3.1 and Turbo Assembler 5.0, in the style of HD-COPY. It reads a disk sector by
sector, then formats, writes and verifies it onto another. Its images start with an eight-byte
header (`GMB`, the disk type, then tracks, heads and sectors per track), so editing the
header writes an image onto a disk of a different geometry. The interface is in Spanish:
*Leer* (read), *Escribir* (write), *Formatear* (format).

## Run it

With [DOSBox Staging](https://www.dosbox-staging.org): `dosbox SDCOPY.EXE`. Mount a floppy image as `A:` to give it something to read.

## Read more

[SDCopy](https://kronuz.github.io/projects/early-work/sdcopy/) on my blog.

Part of my [early work](https://kronuz.github.io/projects/early-work/), the projects from my first website, recovered from an old backup.

Released under the MIT license, see `LICENSE`.
