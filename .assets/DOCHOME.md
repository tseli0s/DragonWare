## DragonWare Source Code Documentation
Welcome! Here you can find documentation for DragonWare's source code. It is automatically generated from comments in function declarations, then converted to a nice interface using [Doxygen](https://doxygen.nl) with search bars and nicer formatting.

The documentation here provides documentation on every single component of DragonWare:
- **The Boot Manager**, found under `bootmanager/`,
- **The microkernel**, found under `sys/`,
- **The freestanding library**, found under `freestanding/`,
- **The DragonWare C Library**, found under `libc/`, and
- **The DragonWare User Library**, found under `dwuser/`

The only parts excluded are the internal implementations of userland applications that ship with DragonWare, except their public facing communication protocols.

It's intended to make it easier for outsiders to understand the source code without having to memorize precisely what each piece of the codebase does.

## How do I download it?
Because it's intended to be browsed online, there's no download link. However, you can download the source code of DragonWare, and run `doxygen` within it. Documentation will then be generated under `docs/`, and you can also generate it in a multitude of formats if you configure the tool properly.

## License
All documentation is provided under the [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) license. See the file [COPYING-DOCS](../COPYING-DOCS) for more details and terms about reuse, distribution, et al.