# Third-Party Licences

shl is licensed under the MIT licence. See [LICENSE](LICENSE) for details.

The Linux binary distribution incorporates third-party software components, which are subject to their respective licences.

## Tree-sitter

- Version: 0.26.3
- Project: https://github.com/tree-sitter/tree-sitter
- Copyright: Copyright (c) 2018 Max Brunsfeld
- Licence: MIT
- Licence file: `licenses/tree-sitter.txt`

### Unicode

Tree-sitter includes Unicode software derived from ICU.

- Project: https://icu.unicode.org/
- Copyright: Copyright © 1991-2019 Unicode, Inc.
- Licence: Unicode/ICU licence and accompanying third-party notices
- Licence file: `licenses/tree-sitter-unicode.txt`

## fmt

- Version: 12.0.0
- Project: https://github.com/fmtlib/fmt
- Copyright: Copyright (c) 2012 - present, Victor Zverovich and {fmt} contributors
- Licence: MIT with an optional exception for embedded compiled code
- Licence file: `licenses/fmt.txt`

## GCC Runtime Libraries

The Linux binary distribution is built using GCC and statically links portions of the GCC runtime libraries, including libstdc++ and libgcc.

- Project: https://gcc.gnu.org/
- Copyright: Free Software Foundation, Inc. and respective contributors
- Licence: GNU General Public License version 3, with the GCC Runtime Library Exception version 3.1
- Licence files:
    - `licenses/gcc-copying.txt`
    - `licenses/gcc-runtime-exception.txt`

The GCC Runtime Library Exception permits eligible compiled applications to be distributed under their own licence terms.

## Licence Availability

The accompanying `licenses` directory in the binary distribution contains the third-party licence texts.

Third-party components remain subject to their respective licence terms. The MIT licence applicable to shl does not replace these terms.
