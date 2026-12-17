/*
Copyright libOpenCOR contributors.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

import assert from 'node:assert';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

import libOpenCOR from './libopencor.js';

const loc = await libOpenCOR();

test.describe('Version tests', () => {
  test('libOpenCOR', () => {
    const TEN_BILLION = 10000000000n;
    const TEN_THOUSAND = 10000n;
    const HUNDRED = 100n;
    const TEN = 10n;

    const versionString = fs
      .readFileSync(path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../VERSION.txt'), 'utf8')
      .split(/\r?\n/)[0];

    const VERSION_REGEX = /^(\d+)\.(\d{8})\.(\d+)$/;

    const match = versionString.match(VERSION_REGEX);

    assert.ok(match);

    const majorVersion = BigInt(match[1]);
    const year = BigInt(match[2].substring(0, 4));
    const month = BigInt(match[2].substring(4, 6));
    const day = BigInt(match[2].substring(6, 8));
    const patchVersion = BigInt(match[3]);
    let version = 0n;
    let number = TEN_BILLION * majorVersion + HUNDRED * (TEN_THOUSAND * year + HUNDRED * month + day) + patchVersion;

    for (let i = 0n; number !== 0n; i += 4n) {
      version |= (number % TEN) << i;
      number /= TEN;
    }

    assert.strictEqual(loc.version(), version);
    assert.strictEqual(loc.versionString(), versionString);

    // The version is a big integer and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.version(), 'bigint');
    assert.strictEqual(typeof loc.versionString(), 'string');
  });

  test('libCellML', () => {
    assert.strictEqual(loc.libcellmlVersion(), 0x000702);
    assert.strictEqual(loc.libcellmlVersionString(), '0.7.2');

    // The version is a number and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.libcellmlVersion(), 'number');
    assert.strictEqual(typeof loc.libcellmlVersionString(), 'string');
  });

  test('libCOMBINE', () => {
    assert.strictEqual(loc.libcombineVersion(), 220);
    assert.strictEqual(loc.libcombineVersionString(), '0.2.20');

    // The version is a number and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.libcombineVersion(), 'number');
    assert.strictEqual(typeof loc.libcombineVersionString(), 'string');
  });

  test('libSEDML', () => {
    assert.strictEqual(loc.libsedmlVersion(), 20034);
    assert.strictEqual(loc.libsedmlVersionString(), '2.0.34');

    // The version is a number and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.libsedmlVersion(), 'number');
    assert.strictEqual(typeof loc.libsedmlVersionString(), 'string');
  });

  test('LLVM', () => {
    assert.strictEqual(loc.llvmVersion(), 0x220108);
    assert.strictEqual(loc.llvmVersionString(), '22.1.8');

    // The version is a number and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.llvmVersion(), 'number');
    assert.strictEqual(typeof loc.llvmVersionString(), 'string');
  });

  test('SUNDIALS', () => {
    assert.strictEqual(loc.sundialsVersion(), 0x070900);
    assert.strictEqual(loc.sundialsVersionString(), '7.9.0');

    // The version is a number and the version string is a string.
    // Note: this has no C++ equivalent since C++ is statically typed.

    assert.strictEqual(typeof loc.sundialsVersion(), 'number');
    assert.strictEqual(typeof loc.sundialsVersionString(), 'string');
  });
});
