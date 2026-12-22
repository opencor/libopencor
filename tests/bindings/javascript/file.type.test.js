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
import { assertIssues } from './utils.js';

const loc = await libOpenCOR();

const EXPECTED_UNKNOWN_FILE_ISSUES = [
  [loc.Issue.Type.ERROR, 'The file is not a CellML file, a SED-ML file, or an OMEX file.']
];

test.describe('File type tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('Irretrievable file', () => {
    // Note: the file is of unknown type and has no issues since our JavaScript bindings never retrieve the contents of
    //       a file.

    const file = new loc.File(utils.resourcePath('irretrievable_file.txt'));

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, []);
  });

  test('Unknown file', () => {
    const file = new loc.File(utils.resourcePath('unknown_file.txt'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);
  });

  test('SBML file', () => {
    const file = new loc.File(utils.resourcePath('sbml.sbml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);
  });

  test('Error SED-ML file', () => {
    const file = new loc.File(utils.resourcePath('error.sedml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.SEDML_FILE.value);
  });

  test('CellML 1.x file', () => {
    const file = new loc.File(utils.resourcePath('cellml_1_x.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
  });

  test('SED-ML 1.x file', () => {
    const file = new loc.File(utils.resourcePath('cellml_1_x.sedml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.SEDML_FILE.value);
  });

  test('OMEX 1.x file', () => {
    const file = new loc.File(utils.resourcePath('cellml_1_x.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
  });

  test('CellML 2 file', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
  });

  test('SED-ML 2 file', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.sedml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.SEDML_FILE.value);
  });

  test('OMEX 2 file', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
  });

  test('CellML file with XML entities', () => {
    // The XML entities of a CellML file are expanded, be it a file that we open or one that is imported.

    const file = new loc.File(utils.resourcePath('api/file/xml_entities.cellml'));

    file.setContents(utils.fileContents(file.path));

    const importFile = new loc.File(utils.resourcePath('api/file/xml_entities_import.cellml'));

    importFile.setContents(utils.fileContents(importFile.path));

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
    assert.strictEqual(file.hasIssues, false);
    assert.strictEqual(importFile.type.value, loc.File.Type.CELLML_FILE.value);
    assert.strictEqual(importFile.hasIssues, false);
  });

  test('SED-ML file with XML entities', () => {
    // The XML entities of a SED-ML file are expanded, including when looking for the NLA solver of a simulation.

    const cellmlFile = new loc.File(utils.resourcePath('api/file/xml_entities.cellml'));

    cellmlFile.setContents(utils.fileContents(cellmlFile.path));

    const file = new loc.File(utils.resourcePath('api/file/xml_entities.sedml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.SEDML_FILE.value);
    assert.strictEqual(file.hasIssues, false);

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.hasIssues, false);
    assert.strictEqual(document.simulationCount, 2);
    assert.strictEqual(document.simulation(0).nlaSolver.maximumNumberOfIterations, 123);
    assert.strictEqual(document.simulation(1).nlaSolver.maximumNumberOfIterations, 456);
  });

  test('Unknown file with XML entities', () => {
    // A file with XML entities that is neither a CellML file nor a SED-ML file is an unknown file, as is a CellML file
    // which XML entities cannot be expanded because one of them references itself or because they would require too
    // much memory.

    const ENTITY_COUNT = 10;

    const file = new loc.File(utils.resourcePath('xml_entities.xml'));

    file.setContents(new TextEncoder().encode("<!DOCTYPE root [<!ENTITY entity '<element/>'>]><root>&entity;</root>"));

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);

    file.setContents(
      new TextEncoder().encode(
        '<!DOCTYPE model [<!ENTITY a \'&b;\'><!ENTITY b \'&a;\'>]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&a;</model>'
      )
    );

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);

    let entities = "<!ENTITY e0 'Some contents.'>";

    for (let i = 1; i < ENTITY_COUNT; ++i) {
      const entity = `&e${i - 1};`;

      entities += `<!ENTITY e${i} '`;

      for (let j = 0; j < ENTITY_COUNT; ++j) {
        entities += entity;
      }

      entities += "'>";
    }

    file.setContents(
      new TextEncoder().encode(
        `<!DOCTYPE model [${entities}]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&e9;</model>`
      )
    );

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);
  });

  test('CellML file with external XML entity', () => {
    // An external XML entity is never loaded, so a reference to it is ignored.

    const file = new loc.File(utils.resourcePath('xml_entities.xml'));

    file.setContents(
      new TextEncoder().encode(
        '<!DOCTYPE model [<!ENTITY entity SYSTEM \'unknown_file.txt\'>]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&entity;</model>'
      )
    );

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
  });

  test('Unknown virtual file', () => {
    const filePath = utils.resourcePath('unknown_file.txt');
    const file = new loc.File(filePath);

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assert.deepStrictEqual(file.contents(), Uint8Array.from([]));

    file.setContents(utils.fileContents(filePath));

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assertIssues(loc, file, EXPECTED_UNKNOWN_FILE_ISSUES);
  });

  test('CellML virtual file', () => {
    const filePath = utils.resourcePath('cellml_2.cellml');
    const file = new loc.File(filePath);

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assert.deepStrictEqual(file.contents(), Uint8Array.from([]));

    file.setContents(utils.fileContents(filePath));

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
  });

  test('SED-ML virtual file', () => {
    const filePath = utils.resourcePath('cellml_2.sedml');
    const file = new loc.File(filePath);

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assert.deepStrictEqual(file.contents(), Uint8Array.from([]));

    file.setContents(utils.fileContents(filePath));

    assert.strictEqual(file.type.value, loc.File.Type.SEDML_FILE.value);
  });

  test('OMEX virtual file', () => {
    const filePath = utils.resourcePath('cellml_2.omex');
    const file = new loc.File(filePath);

    assert.strictEqual(file.type.value, loc.File.Type.UNKNOWN_FILE.value);
    assert.deepStrictEqual(file.contents(), Uint8Array.from([]));

    file.setContents(utils.fileContents(filePath));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
  });
});
