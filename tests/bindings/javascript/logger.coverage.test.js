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
import test from 'node:test';

import libOpenCOR from './libopencor.js';
import * as utils from './utils.js';

const loc = await libOpenCOR();

test.describe('Logger coverage tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('Has issues', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasIssues, false);
  });

  test('Issue count', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.issueCount, 0);
  });

  test('Issues', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.issues.length, 0);
  });

  test('Issue', () => {
    const file = new loc.File(utils.resourcePath('error.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.notStrictEqual(file.issue(0), null);
    assert.strictEqual(file.issue(file.issueCount), null);
  });

  test('Issue to string', () => {
    // Note: this has no C++ equivalent since an issue cannot be converted to a string in C++.

    const file = new loc.File(utils.resourcePath('error.cellml'));

    file.setContents(utils.fileContents(file.path));

    const issue = file.issue(0);

    assert.notStrictEqual(issue, null);
    assert.strictEqual(String(issue), issue.description);
  });

  test('Has errors', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasErrors, false);
  });

  test('Error count', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.errorCount, 0);
  });

  test('Errors', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.errors.length, 0);
  });

  test('Error', () => {
    const file = new loc.File(utils.resourcePath('error.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.notStrictEqual(file.error(0), null);
    assert.strictEqual(file.error(file.errorCount), null);
  });

  test('Has warnings', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasWarnings, false);
  });

  test('Warning count', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.warningCount, 0);
  });

  test('Warnings', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.warnings.length, 0);
  });

  test('Warning', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.sedml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.notStrictEqual(document.warning(0), null);
    assert.strictEqual(document.warning(document.warningCount), null);
  });
});
