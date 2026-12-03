#!/usr/bin/env python3
"""Install the EE compiler: GCC 2.95.3 (SN BUILD 1.14) with the SN ps2eeas 1.9.6.516 assembler."""

import argparse
import hashlib
import io
from pathlib import Path
import tarfile
import urllib.request

URL = ('https://github.com/decompme/compilers/releases/download/compilers/'
       'ee-gcc2.95.3-114.tar.gz')
ARCHIVE_SHA256 = 'dbc2c8c764631788d4cbb4c848c3cb0002fded0f4a95bae39e6d8b794391a6cb'
FILES = {
    'bin/ee-gcc.exe': '522d28f9d74ddfce89568437156c8ee323c806de525d99907f698050dee8d81e',
    'lib/gcc-lib/ee/2.95.3/cc1plus.exe': 'b390a75f4f036533f5bd2a1401c8bd03aa6e4f55f5001371e0265c1518de9520',
    'lib/gcc-lib/ee/2.95.3/cc1.exe': '7bccdee8d6cc6bc56a84824cadb9c5ce546a1aa7f9b836447d2482408c5c5832',
    'lib/gcc-lib/ee/2.95.3/cpp.exe': '271e9a55b782153acf303566c93c18ea30253e9c14d4df4daa55c521ead92eef',
    'lib/gcc-lib/ee/2.95.3/specs': '7b5520c0d9d04623b899ba80dbd713635a0aa17f0e58f7ba58b30c443cd48d76',
    'lib/gcc-lib/ee/2.95.3/ps2eeas.exe': '44bcd9aaa229d8a453730142792d542e56da14761e9677cffcd1a183f603836d',
}


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def installed(dest):
    return all((dest / name).exists() and sha256((dest / name).read_bytes()) == digest
               for name, digest in FILES.items())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dest', type=Path, default=Path('tools/cc'))
    parser.add_argument('--archive', type=Path, help='Use a previously downloaded archive')
    args = parser.parse_args()
    if installed(args.dest):
        print(f'Verified GCC 2.95.3 (SN BUILD 1.14): {args.dest}')
        return
    if args.archive:
        archive = args.archive.read_bytes()
    else:
        print(f'Downloading {URL}')
        with urllib.request.urlopen(URL, timeout=60) as response:
            archive = response.read()
    if sha256(archive) != ARCHIVE_SHA256:
        raise SystemExit(f'Compiler archive: SHA-256 mismatch: {sha256(archive)}')
    with tarfile.open(fileobj=io.BytesIO(archive), mode='r:gz') as tar:
        for name, digest in FILES.items():
            with tar.extractfile(name) as stream:
                data = stream.read()
            if sha256(data) != digest:
                raise SystemExit(f'{name}: SHA-256 mismatch: {sha256(data)}')
            path = args.dest / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    print(f'Installed GCC 2.95.3 (SN BUILD 1.14): {args.dest}')


if __name__ == '__main__':
    main()
