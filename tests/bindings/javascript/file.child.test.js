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
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';

import libOpenCOR from './libopencor.js';
import * as utils from './utils.js';

const loc = await libOpenCOR();

test.describe('File child tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  function doTestDataset(number, specificChildFileNames) {
    const file = new loc.File(utils.resourcePath(`api/file/dataset_${number}.omex`));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasChildFiles, true);
    assert.strictEqual(file.childFileCount, specificChildFileNames.length + 1);
    assert.strictEqual(file.childFileNames.length, specificChildFileNames.length + 1);
    assert.strictEqual(file.childFiles.length, specificChildFileNames.length + 1);

    let index = -1;
    const simulationFile = file.childFileFromFileName('simulation.json');

    assert.notStrictEqual(file.childFile(++index), null);
    assert.notStrictEqual(simulationFile, null);

    for (let i = 0; i < specificChildFileNames.length; ++i) {
      assert.notStrictEqual(file.childFile(++index), null);
      assert.notStrictEqual(file.childFileFromFileName(specificChildFileNames[i]), null);
    }

    assert.strictEqual(file.childFile(++index), null);
    assert.strictEqual(file.childFileFromFileName(utils.resourcePath('unknown_file.txt')), null);

    assert.strictEqual(
      new TextDecoder().decode(simulationFile.contents()),
      utils.textFileContents(utils.resourcePath(`api/file/dataset_${number}.json`))
    );
  }

  test('No child files', () => {
    const filePath = utils.resourcePath('unknown_file.txt');
    const file = new loc.File(filePath);

    assert.strictEqual(file.hasChildFiles, false);
    assert.strictEqual(file.childFileCount, 0);
    assert.strictEqual(file.childFileNames.length, 0);
    assert.strictEqual(file.childFiles.length, 0);
    assert.strictEqual(file.childFile(0), null);
    assert.strictEqual(file.childFileFromFileName(filePath), null);
    assert.strictEqual(file.masterFile, null);
  });

  test('Master file', () => {
    // A master file may be flagged as such in the manifest or, if no file is flagged as such, be the only SED-ML file
    // or, if there is no SED-ML file, the only CellML file. Otherwise, there is no master file.

    let file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile.isAliasOf(file.childFile(0)), true);
    assert.strictEqual(file.masterFile.type.value, loc.File.Type.CELLML_FILE.value);

    file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile.isAliasOf(file.childFile(0)), true);
    assert.strictEqual(file.masterFile.type.value, loc.File.Type.SEDML_FILE.value);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile.isAliasOf(file.childFile(0)), true);
    assert.strictEqual(file.masterFile.type.value, loc.File.Type.CELLML_FILE.value);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_sedml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile.isAliasOf(file.childFile(0)), true);
    assert.strictEqual(file.masterFile.type.value, loc.File.Type.SEDML_FILE.value);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_several_cellml_files.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile, null);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_several_sedml_files.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.masterFile, null);
  });

  test('Set child file contents', () => {
    // Setting the contents of a child file replaces the contents of an existing child file or adds a new child file,
    // but only for an OMEX file and only if the child file is located within the OMEX file.

    let file = new loc.File(utils.resourcePath('unknown_file.txt'));
    const someContents = new TextEncoder().encode('Some contents.');

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.setChildFileContents('file.txt', someContents), null);

    file = new loc.File(utils.resourcePath('api/file/dataset_135.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.setChildFileContents('../file.txt', someContents), null);
    assert.strictEqual(
      file
        .setChildFileContents('./simulation.json', someContents)
        .isAliasOf(file.childFileFromFileName('simulation.json')),
      true
    );
    assert.deepStrictEqual(file.childFileFromFileName('simulation.json').contents(), someContents);
    assert.strictEqual(file.childFileCount, 2);

    const childFile = file.setChildFileContents('file.txt', someContents);

    assert.strictEqual(childFile.isAliasOf(file.childFileFromFileName('file.txt')), true);
    assert.deepStrictEqual(childFile.contents(), someContents);
    assert.strictEqual(file.childFileCount, 3);
  });

  test('Set child file contents with unusable location', () => {
    // A child file cannot be added using the location of a directory or a location that is not normalised, but such a
    // location can be used to set the contents of an existing child file, as long as it is not that of a directory.

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    const someContents = new TextEncoder().encode('Some contents.');

    for (const fileName of [
      'new/',
      'new%2F',
      'new/.',
      'a/../b.txt',
      'a/%2E%2E/b.txt',
      'a/./b.txt',
      '././b.txt',
      'a//b.txt',
      '//b.txt'
    ]) {
      assert.strictEqual(file.setChildFileContents(fileName, someContents), null);
    }

    assert.strictEqual(file.setChildFileContents('cellml_2.cellml/', someContents), null);
    assert.strictEqual(file.childFileCount, 2);

    assert.strictEqual(
      file
        .setChildFileContents('a/../cellml_2.cellml', someContents)
        .isAliasOf(file.childFileFromFileName('cellml_2.cellml')),
      true
    );
    assert.strictEqual(file.childFileCount, 2);

    for (const fileName of ['a.txt', './b.txt', '/c.txt', 'd/e%20f.txt', '..g.txt']) {
      assert.notStrictEqual(file.setChildFileContents(fileName, someContents), null);
    }

    assert.strictEqual(file.childFileCount, 7);
  });

  test('Set child file contents of imported file', () => {
    // Setting the contents of a child file that is imported, be it directly or indirectly, by some other child files
    // results in those other child files using its new contents.

    const VARIABLE_VALUES_FILE_NAME = 'components/default-variable-values.cellml';
    const UNITS_FILE_NAME = 'components/units.cellml';
    const INITIAL_VALUE = 'initial_value="0" name="V_initial"';
    const NEW_INITIAL_VALUE = 'initial_value="10" name="V_initial"';
    const V_INDEX = 0;
    const V_INITIAL = 0.0;
    const NEW_V_INITIAL = 10.0;

    const file = new loc.File(utils.resourcePath('api/file/hh52_with_imports.omex'));

    file.setContents(utils.fileContents(file.path));

    const cellmlFile = file.childFileFromFileName('hh52.cellml');
    const variableValuesFile = file.childFileFromFileName(VARIABLE_VALUES_FILE_NAME);
    const variableValuesContents = variableValuesFile.contents();
    const unitsContents = file.childFileFromFileName(UNITS_FILE_NAME).contents();
    let newVariableValues = new TextDecoder().decode(variableValuesContents);
    const someContents = new TextEncoder().encode('Some contents.');
    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    newVariableValues = newVariableValues.replace(INITIAL_VALUE, NEW_INITIAL_VALUE);

    instance.run();

    assert.strictEqual(instance.tasks[0].stateName(V_INDEX), '_model/V');
    assert.strictEqual(instance.tasks[0].state(V_INDEX)[0], V_INITIAL);

    // Change the contents of a file that is directly imported.

    file.setChildFileContents(VARIABLE_VALUES_FILE_NAME, new TextEncoder().encode(newVariableValues));

    const newInstance = document.instantiate();

    newInstance.run();

    assert.strictEqual(newInstance.hasIssues, false);
    assert.strictEqual(newInstance.tasks[0].state(V_INDEX)[0], NEW_V_INITIAL);

    // An instance that was created before the change is unaffected by it.

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.tasks[0].state(V_INDEX)[0], V_INITIAL);

    // Break and then fix a file that is directly imported.

    file.setChildFileContents(VARIABLE_VALUES_FILE_NAME, someContents);

    assert.strictEqual(cellmlFile.hasErrors, true);
    assert.strictEqual(document.instantiate().hasErrors, true);

    file.setChildFileContents(VARIABLE_VALUES_FILE_NAME, variableValuesContents);

    assert.strictEqual(cellmlFile.hasErrors, false);
    assert.strictEqual(document.instantiate().hasErrors, false);

    // Break and then fix a file that is both directly and indirectly imported.

    file.setChildFileContents(UNITS_FILE_NAME, someContents);

    assert.strictEqual(cellmlFile.hasErrors, true);
    assert.strictEqual(variableValuesFile.hasErrors, true);

    file.setChildFileContents(UNITS_FILE_NAME, unitsContents);

    assert.strictEqual(cellmlFile.hasErrors, false);
    assert.strictEqual(variableValuesFile.hasErrors, false);
  });

  test('Set child file contents of missing imported file', () => {
    // Adding a child file that is imported, be it directly or indirectly, by another child file, but that was missing,
    // results in that other child file using it.

    const contents = (fileName) =>
      utils.fileContents(utils.resourcePath('support/cellml/model_with_nested_imports/' + fileName));
    const file = new loc.File(utils.resourcePath('api/file/dataset_135.omex'));

    file.setContents(utils.fileContents(file.path));

    const modelFile = file.setChildFileContents('model.cellml', contents('model.cellml'));
    let unresolvedReferences = modelFile.unresolvedReferences;

    assert.strictEqual(modelFile.hasErrors, true);

    const componentFile = file.setChildFileContents(
      'components/component.cellml',
      contents('components/component.cellml')
    );

    assert.deepStrictEqual([...unresolvedReferences], [componentFile.path]);

    unresolvedReferences = modelFile.unresolvedReferences;

    assert.strictEqual(modelFile.hasErrors, true);

    const unitsFile = file.setChildFileContents('units.cellml', contents('units.cellml'));

    assert.deepStrictEqual([...unresolvedReferences], [unitsFile.path]);
    assert.strictEqual(modelFile.hasIssues, false);
    assert.deepStrictEqual([...modelFile.unresolvedReferences], []);
  });

  test('OMEX contents', () => {
    // The contents of an OMEX file are rebuilt using the current contents of its child files and, if given, the
    // serialisation of a simulation experiment description that was created from it, which is written to its master
    // file or, if its master file is a CellML file, to a new SED-ML file, which becomes its master file.

    let file = new loc.File(utils.resourcePath('unknown_file.txt'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.omexContents().length, 0);

    file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const someContents = new TextEncoder().encode('Some contents.');
    const otherFile = new loc.File(utils.resourcePath('cellml_2.omex'));

    otherFile.setContents(utils.fileContents(otherFile.path));
    file.setChildFileContents('file.txt', someContents);

    assert.strictEqual(file.omexContents(new loc.SedDocument(otherFile)).length, 0);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'file.txt']);
    assert.deepStrictEqual(omexFile.childFileFromFileName('file.txt').contents(), someContents);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.cellml')), true);

    const document = new loc.SedDocument(file);

    omexFile.setContents(file.omexContents(document));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'file.txt', 'cellml_2.sedml']);
    assert.deepStrictEqual(omexFile.childFileFromFileName('file.txt').contents(), someContents);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);
    assert.strictEqual(new TextDecoder().decode(omexFile.masterFile.contents()), document.serialise());
  });

  test('OMEX contents with no master file', () => {
    // A simulation experiment description that was created from an OMEX file with no master file has no file to be
    // written to, so nothing is returned rather than an OMEX file without it. The OMEX file can, however, still be
    // rebuilt on its own.

    const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_several_cellml_files.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    assert.strictEqual(file.omexContents(document).length, 0);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2_a.cellml', 'cellml_2_b.cellml']);
    assert.strictEqual(omexFile.masterFile, null);
  });

  test('OMEX contents with unknown master file', () => {
    // A simulation experiment description that was created from an OMEX file with an unknown master file (i.e. neither
    // a CellML file nor a SED-ML file) has no file to be written to either.

    const file = new loc.File(utils.resourcePath('api/sed/unknown_direct_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    assert.strictEqual(file.omexContents(document).length, 0);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['file.cellml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('file.cellml')), true);
    assert.deepStrictEqual(omexFile.masterFile.contents(), file.masterFile.contents());
  });

  test('OMEX contents with modified master file', () => {
    // A simulation experiment description that was created from a CellML file is written to a new SED-ML file, even if
    // the contents of the CellML file have since been set to something that is not a CellML file.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    for (const contents of [new TextEncoder().encode('Some contents.'), sedmlContents]) {
      const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

      file.setContents(utils.fileContents(file.path));

      const document = new loc.SedDocument(file);

      file.setChildFileContents('cellml_2.cellml', contents);

      omexFile.setContents(file.omexContents(document));

      assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml']);
      assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);
      assert.deepStrictEqual(omexFile.childFileFromFileName('cellml_2.cellml').contents(), contents);
      assert.strictEqual(new TextDecoder().decode(omexFile.masterFile.contents()), document.serialise());

      loc.FileManager.instance().unmanage(file);
    }

    // On the other hand, a simulation experiment description that was created from an OMEX file with an unknown master
    // file still cannot be written to the OMEX file, even if that master file has since become a CellML file.

    const file = new loc.File(utils.resourcePath('api/sed/unknown_direct_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    file.setChildFileContents('file.cellml', cellmlContents);

    assert.strictEqual(file.omexContents(document).length, 0);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['file.cellml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('file.cellml')), true);
    assert.deepStrictEqual(omexFile.masterFile.contents(), cellmlContents);
  });

  test('OMEX contents with unlisted files', () => {
    // The files of an OMEX file that are not listed in its manifest are not child files, but they are kept when the
    // OMEX file is rebuilt. This means that a new SED-ML file cannot be named after one of them, be it in the original
    // OMEX file or in a rebuilt one, but such a file can be replaced by adding a child file with the same name.

    const file = new loc.File(utils.resourcePath('api/file/unlisted_files.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml']);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents(new loc.SedDocument(file)));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'cellml_2_1.sedml']);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml']);

    omexFile.setContents(omexFile.omexContents(new loc.SedDocument(omexFile)));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'cellml_2_1.sedml']);

    const someContents = new TextEncoder().encode('Some contents.');

    file.setChildFileContents('README.txt', someContents);
    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'README.txt']);
    assert.deepStrictEqual(omexFile.childFileFromFileName('README.txt').contents(), someContents);
  });

  test('OMEX contents with percent-encoded unlisted file', () => {
    // A file that is not listed in the manifest of an OMEX file, whether it can be read or not, can also be replaced by
    // adding a child file with a percent-encoded version of its name.

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));
    const someContents = new TextEncoder().encode('Some contents.');

    for (const [omexFileName, fileName] of [
      ['api/file/unlisted_files.omex', 'README%2Etxt'],
      ['support/omex/unreadable_unlisted_files.omex', 'unsupported%2Etxt']
    ]) {
      const file = new loc.File(utils.resourcePath(omexFileName));

      file.setContents(utils.fileContents(file.path));

      file.setChildFileContents(fileName, someContents);
      omexFile.setContents(file.omexContents());

      assert.strictEqual(omexFile.hasIssues, false);
      assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', fileName]);
      assert.deepStrictEqual(omexFile.childFileFromFileName(fileName).contents(), someContents);
    }
  });

  test('OMEX contents with unreadable ignored files', () => {
    // The files of an OMEX file that are listed in its manifest, but that are ignored, are kept when the OMEX file is
    // rebuilt, unless they cannot be read (e.g. because they use an unsupported compression method or are corrupted).
    // In the OMEX file below, one of the latter is the same as other.cellml and is flagged as the master file, so
    // other.cellml must remain the master file.

    const IGNORED_FILE_COUNT = 4;

    let file = new loc.File(utils.resourcePath('api/file/unreadable_ignored_files.omex'));

    file.setContents(utils.fileContents(file.path));

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    assert.strictEqual(file.issueCount, IGNORED_FILE_COUNT);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('other.cellml')), true);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.issueCount, 1);
    assert.strictEqual(
      omexFile.issue(0).description,
      "OMEX file: the file '../readable.txt' is not located within the OMEX file. It has been ignored."
    );
    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'other.cellml']);
    assert.deepStrictEqual(
      omexFile.childFileFromFileName('cellml_2.cellml').contents(),
      file.childFileFromFileName('cellml_2.cellml').contents()
    );
    assert.deepStrictEqual(
      omexFile.childFileFromFileName('other.cellml').contents(),
      file.childFileFromFileName('other.cellml').contents()
    );
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('other.cellml')), true);

    // The file that is flagged as the master file is located outside of the OMEX file, so it is not our master file.

    file = new loc.File(utils.resourcePath('api/file/unreadable_ignored_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.hasIssues, false);
    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.cellml')), true);
  });

  test('OMEX file with unreadable files', () => {
    // A child file that cannot be read (e.g. because it uses an unsupported compression method or is corrupted) has no
    // contents, but it can still be the master file and have its contents set. The same is true for a child file that
    // is missing from the OMEX file, but not for the manifest if it lists itself, in which case we don't get told about
    // it.

    const UNREADABLE_OR_MISSING_FILE_COUNT = 6;

    const file = new loc.File(utils.resourcePath('api/file/unreadable_files.omex'));

    file.setContents(utils.fileContents(file.path));

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));
    const someContents = new TextEncoder().encode('Some contents.');

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.issueCount, UNREADABLE_OR_MISSING_FILE_COUNT);
    assert.strictEqual(
      file.issue(0).description,
      "OMEX file: the file 'cellml_2.sedml' cannot be extracted from the OMEX file. Its contents have been left empty."
    );
    assert.deepStrictEqual(
      [...file.childFileNames],
      [
        'cellml_2.cellml',
        'cellml_2.sedml',
        'unsupported%20file.txt',
        'corrupted.txt',
        'truncated.txt',
        'metadata.rdf',
        'missing.txt',
        'manifest.xml'
      ]
    );
    assert.strictEqual(file.childFileFromFileName('cellml_2.cellml').type.value, loc.File.Type.CELLML_FILE.value);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);

    for (const fileName of [
      'cellml_2.sedml',
      'unsupported%20file.txt',
      'corrupted.txt',
      'truncated.txt',
      'metadata.rdf',
      'missing.txt',
      'manifest.xml'
    ]) {
      assert.strictEqual(file.childFileFromFileName(fileName).contents().length, 0);
    }

    file.setChildFileContents('unsupported%20file.txt', someContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.issueCount, 1);
    assert.strictEqual(
      omexFile.issue(0).description,
      "OMEX file: the file 'missing.txt' is missing from the OMEX file. Its contents have been left empty."
    );
    assert.deepStrictEqual([...omexFile.childFileNames], [...file.childFileNames]);
    assert.deepStrictEqual(
      omexFile.childFileFromFileName('cellml_2.cellml').contents(),
      file.childFileFromFileName('cellml_2.cellml').contents()
    );
    assert.deepStrictEqual(omexFile.childFileFromFileName('unsupported%20file.txt').contents(), someContents);
    assert.strictEqual(omexFile.childFileFromFileName('corrupted.txt').contents().length, 0);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);
  });

  test('OMEX file with missing files', () => {
    // A file that is listed in the manifest, but that is missing from the OMEX file (e.g. because it is a remote file),
    // is still missing from the rebuilt OMEX file, unless its contents have been set, even if to some empty contents.

    const OUTSIDE_WARNING =
      "OMEX file: the file '../file.txt' is not located within the OMEX file. It has been ignored.";
    const MISSING_WARNING =
      "OMEX file: the file './missing%20file.txt' is missing from the OMEX file. Its contents have been left empty.";
    const REMOTE_WARNING =
      "OMEX file: the file 'https://example.com/file.txt' is missing from the OMEX file. Its contents have been left empty.";
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.WARNING, MISSING_WARNING],
      [loc.Issue.Type.WARNING, REMOTE_WARNING],
      [loc.Issue.Type.WARNING, OUTSIDE_WARNING]
    ];
    const EXPECTED_ISSUES_WITH_NO_MISSING_FILE = [
      [loc.Issue.Type.WARNING, REMOTE_WARNING],
      [loc.Issue.Type.WARNING, OUTSIDE_WARNING]
    ];

    const file = new loc.File(utils.resourcePath('api/file/missing_files.omex'));

    file.setContents(utils.fileContents(file.path));

    utils.assertIssues(loc, file, EXPECTED_ISSUES);
    assert.deepStrictEqual(
      [...file.childFileNames],
      ['cellml_2.cellml', 'empty.txt', './missing%20file.txt', 'https://example.com/file.txt']
    );

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    utils.assertIssues(loc, omexFile, EXPECTED_ISSUES);
    assert.deepStrictEqual([...omexFile.childFileNames], [...file.childFileNames]);
    assert.deepStrictEqual(
      omexFile.childFileFromFileName('cellml_2.cellml').contents(),
      file.childFileFromFileName('cellml_2.cellml').contents()
    );

    for (const contents of [new TextEncoder().encode('Some contents.'), new Uint8Array()]) {
      file.setChildFileContents('missing file.txt', contents);

      omexFile.setContents(file.omexContents());

      utils.assertIssues(loc, omexFile, EXPECTED_ISSUES_WITH_NO_MISSING_FILE);
      assert.deepStrictEqual([...omexFile.childFileNames], [...file.childFileNames]);
      assert.deepStrictEqual(omexFile.childFileFromFileName('missing file.txt').contents(), contents);
    }
  });

  test('OMEX file with unreadable manifest file', () => {
    // An OMEX file with a manifest that cannot be read is similar to one with no manifest, except that we get told
    // about it.

    const file = new loc.File(utils.resourcePath('api/file/unreadable_manifest_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));
    const someContents = new TextEncoder().encode('Some contents.');

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.issueCount, 1);
    assert.strictEqual(
      file.issue(0).description,
      'OMEX file: the manifest of the OMEX file cannot be extracted. The files in the OMEX file have been ignored.'
    );
    assert.strictEqual(file.hasChildFiles, false);
    assert.deepStrictEqual(file.omexContents(), file.contents());

    file.setChildFileContents('file.txt', someContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.hasIssues, false);
    assert.deepStrictEqual([...omexFile.childFileNames], ['file.txt']);
    assert.deepStrictEqual(omexFile.childFileFromFileName('file.txt').contents(), someContents);
  });

  test('OMEX contents with no manifest file', () => {
    // An OMEX file with no manifest has no child files, so its contents are returned as is, unless some child files are
    // added to it, in which case a manifest is created for them and the original files are kept, but are not listed in
    // that manifest. It also has no master file, so a simulation experiment description that is created from it cannot
    // be written to it, unless a CellML file is added to it beforehand.

    const file = new loc.File(utils.resourcePath('api/sed/no_manifest_file.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.childFileCount, 0);
    assert.deepStrictEqual(file.omexContents(), file.contents());
    assert.strictEqual(file.omexContents(new loc.SedDocument(file)).length, 0);

    file.setChildFileContents('cellml_2.cellml', utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml']);

    omexFile.setContents(file.omexContents(new loc.SedDocument(file)));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'cellml_2_1.sedml']);
  });

  test('OMEX contents with invalid ZIP file', () => {
    // A file that starts like a ZIP file is considered to be an OMEX file, even if it is not actually a ZIP file. It
    // has no child files, so its contents are returned as is, unless some child files are added to it, in which case an
    // actual OMEX file is created for them. It also has no master file, so a simulation experiment description that is
    // created from it cannot be written to it, unless a CellML file is added to it beforehand.

    const file = new loc.File(utils.resourcePath('api/file/invalid.omex'));

    file.setContents(new TextEncoder().encode('PK\x03\x04Some contents.'));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.childFileCount, 0);
    assert.deepStrictEqual(file.omexContents(), file.contents());
    assert.strictEqual(file.omexContents(new loc.SedDocument(file)).length, 0);

    file.setChildFileContents('cellml_2.cellml', utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml']);

    omexFile.setContents(file.omexContents(new loc.SedDocument(file)));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml']);
  });

  test('OMEX contents with nested OMEX files', () => {
    // The changes made to the child files of a nested OMEX file, whatever its level, are part of the rebuilt OMEX file,
    // while a nested OMEX file that has not changed is kept as is.

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    file.setChildFileContents('nested.omex', file.contents());
    file.setChildFileContents('nested.omex', file.omexContents());

    const nestedFile = file.childFileFromFileName('nested.omex');
    const innerNestedFile = nestedFile.childFileFromFileName('nested.omex');
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual(omexFile.childFileFromFileName('nested.omex').contents(), nestedFile.contents());

    // Directly set the contents of an existing child file.

    const someContents = new TextEncoder().encode('Some contents.');

    innerNestedFile.childFileFromFileName('cellml_2.cellml').setContents(someContents);

    omexFile.setContents(file.omexContents());

    const rebuiltNestedFile = omexFile.childFileFromFileName('nested.omex');
    let rebuiltInnerNestedFile = rebuiltNestedFile.childFileFromFileName('nested.omex');

    assert.deepStrictEqual(
      rebuiltNestedFile.childFileFromFileName('cellml_2.cellml').contents(),
      nestedFile.childFileFromFileName('cellml_2.cellml').contents()
    );
    assert.deepStrictEqual(rebuiltInnerNestedFile.childFileFromFileName('cellml_2.cellml').contents(), someContents);
    assert.strictEqual(rebuiltInnerNestedFile.childFileFromFileName('file.txt'), null);

    // Add a new child file.

    innerNestedFile.setChildFileContents('file.txt', someContents);

    omexFile.setContents(file.omexContents());

    rebuiltInnerNestedFile = omexFile.childFileFromFileName('nested.omex').childFileFromFileName('nested.omex');

    assert.deepStrictEqual(rebuiltInnerNestedFile.childFileFromFileName('cellml_2.cellml').contents(), someContents);
    assert.deepStrictEqual(rebuiltInnerNestedFile.childFileFromFileName('file.txt').contents(), someContents);
  });

  test('OMEX contents with nested OMEX file with missing import', () => {
    // A nested OMEX file that has not changed is kept as is, even if it has a SED-ML file which model, listed before it
    // in the manifest, has a missing import, i.e. even if loading the nested OMEX file results in that model trying to
    // resolve its imports again.

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    const omexContents = utils.fileContents(utils.resourcePath('support/omex/model_with_missing_import.omex'));
    const nestedFile = file.setChildFileContents('nested.omex', omexContents);

    assert.deepStrictEqual([...nestedFile.childFileNames], ['./model.cellml', './simulation.sedml']);
    assert.strictEqual(nestedFile.unresolvedReferences.length, 1);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual(omexFile.childFileFromFileName('nested.omex').contents(), omexContents);
  });

  test('OMEX contents with metadata file', () => {
    // An OMEX metadata file is not a child file, but its contents can be set, in which case it becomes one. Its entry
    // in the manifest is then used as is rather than a second one being added for it, even if its location is not the
    // one that was used to set its contents.

    const file = new loc.File(utils.resourcePath('api/file/metadata_file.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml']);

    const someContents = new TextEncoder().encode('Some contents.');

    file.setChildFileContents('metadata.rdf', someContents);
    file.setChildFileContents('file.txt', someContents);

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'metadata.rdf', 'file.txt']);

    // Note: the new contents are not some valid OMEX metadata, so the file is a child file of the rebuilt OMEX file.

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.hasIssues, false);
    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', './metadata.rdf', 'file.txt']);
    assert.deepStrictEqual(omexFile.childFileFromFileName('metadata.rdf').contents(), someContents);
    assert.deepStrictEqual(omexFile.childFileFromFileName('file.txt').contents(), someContents);
  });

  test('OMEX contents with new CellML and SED-ML files', () => {
    // CellML and SED-ML files that are added to an OMEX file are taken into account when creating a simulation
    // experiment description from it, and they are part of the rebuilt OMEX file.

    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'A simulation experiment description cannot be created using an OMEX file with no master file and several SED-ML files.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_several_cellml_files.omex'));

    file.setContents(utils.fileContents(file.path));

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));

    file.setChildFileContents('cellml_2_c.cellml', cellmlContents);
    file.setChildFileContents('cellml_2_a.sedml', sedmlContents);
    file.setChildFileContents('cellml_2_b.sedml', sedmlContents);

    const document = new loc.SedDocument(file);

    utils.assertIssues(loc, document, EXPECTED_ISSUES);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual(
      [...omexFile.childFileNames],
      ['cellml_2_a.cellml', 'cellml_2_b.cellml', 'cellml_2_c.cellml', 'cellml_2_a.sedml', 'cellml_2_b.sedml']
    );
    assert.strictEqual(omexFile.childFileFromFileName('cellml_2_c.cellml').type.value, loc.File.Type.CELLML_FILE.value);
    assert.strictEqual(omexFile.childFileFromFileName('cellml_2_a.sedml').type.value, loc.File.Type.SEDML_FILE.value);
    assert.strictEqual(omexFile.childFileFromFileName('cellml_2_b.sedml').type.value, loc.File.Type.SEDML_FILE.value);
    assert.strictEqual(omexFile.masterFile, null);
  });

  function utf8ZipEntryNames(zipContents) {
    // Return the names, in the local file headers and then in the central directory, of the entries of the given ZIP
    // file that are flagged as being encoded in UTF-8.
    // Note: the contents and the names are Latin-1 strings, i.e. they have one character per byte.

    const LOCAL_FILE_HEADER_SIGNATURE = 'PK\x03\x04';
    const CENTRAL_DIRECTORY_HEADER_SIGNATURE = 'PK\x01\x02';
    const LOCAL_FILE_HEADER_FLAGS_OFFSET = 6;
    const LOCAL_FILE_HEADER_NAME_SIZE_OFFSET = 26;
    const LOCAL_FILE_HEADER_NAME_OFFSET = 30;
    const CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET = 8;
    const CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET = 28;
    const CENTRAL_DIRECTORY_HEADER_NAME_OFFSET = 46;
    const UTF8_FLAG = 0x08;

    const contents = Buffer.from(zipContents).toString('latin1');
    const res = [];

    for (const [signature, flagsOffset, nameSizeOffset, nameOffset] of [
      [
        LOCAL_FILE_HEADER_SIGNATURE,
        LOCAL_FILE_HEADER_FLAGS_OFFSET,
        LOCAL_FILE_HEADER_NAME_SIZE_OFFSET,
        LOCAL_FILE_HEADER_NAME_OFFSET
      ],
      [
        CENTRAL_DIRECTORY_HEADER_SIGNATURE,
        CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET,
        CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET,
        CENTRAL_DIRECTORY_HEADER_NAME_OFFSET
      ]
    ]) {
      for (let i = contents.indexOf(signature); i !== -1; i = contents.indexOf(signature, i + 1)) {
        if ((zipContents[i + flagsOffset + 1] & UTF8_FLAG) !== 0) {
          const nameStart = i + nameOffset;

          res.push(contents.substring(nameStart, nameStart + zipContents[i + nameSizeOffset]));
        }
      }
    }

    return res;
  }

  test('OMEX contents with non-ASCII file names', () => {
    // The non-ASCII file names of a rebuilt OMEX file are flagged as being encoded in UTF-8, so that other tools don't
    // garble them, unless they are not valid UTF-8.

    const EXPECTED_NAMES = ['mod\xC3\xA8le.txt', 'mod\xC3\xA8le.txt'];

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    const someContents = new TextEncoder().encode('Some contents.');

    assert.deepStrictEqual(utf8ZipEntryNames(file.omexContents()), []);

    file.setChildFileContents('mod%C3%A8le.txt', someContents);
    file.setChildFileContents('mod%E8le.txt', someContents);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.hasIssues, false);
    assert.deepStrictEqual(utf8ZipEntryNames(omexFile.contents()), EXPECTED_NAMES);
    assert.deepStrictEqual(omexFile.childFileFromFileName('mod%C3%A8le.txt').contents(), someContents);
    assert.deepStrictEqual(omexFile.childFileFromFileName('mod%E8le.txt').contents(), someContents);
  });

  test('Master file after setting child file contents', () => {
    // Setting the contents of a child file, be it an existing one or a new one, may change the master file, unless it
    // is flagged as such in the manifest. If there are then several candidates, the master file is the one that the
    // OMEX file had when it was loaded, if it is one of them.

    let file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const someContents = new TextEncoder().encode('Some contents.');

    file.setChildFileContents('other.cellml', cellmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.cellml')), true);

    file.setChildFileContents('simulation.sedml', sedmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('simulation.sedml')), true);

    file.setChildFileContents('other.sedml', someContents);

    assert.strictEqual(file.masterFile, null);

    file.setChildFileContents('other.sedml', cellmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('simulation.sedml')), true);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_sedml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    file.setChildFileContents('other.sedml', sedmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);

    file.setChildFileContents('cellml_2.sedml', cellmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('other.sedml')), true);

    file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    file.setChildFileContents('simulation.sedml', sedmlContents);

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.cellml')), true);

    // Check that the master file that an OMEX file had when it was loaded is kept even if it comes after another
    // candidate.

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const omexContents = utils.fileContents(utils.resourcePath('cellml_2.omex'));
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    file.setChildFileContents('cellml_2.cellml', omexContents);
    file.setChildFileContents('other.cellml', cellmlContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('other.cellml')), true);

    omexFile.setChildFileContents('cellml_2.cellml', cellmlContents);

    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('other.cellml')), true);

    file.setChildFileContents('simulation.sedml', sedmlContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('simulation.sedml')), true);

    omexFile.setChildFileContents('cellml_2.cellml', sedmlContents);

    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('simulation.sedml')), true);
  });

  test('Master file after directly setting child file contents', () => {
    // Setting the contents of a child file directly, rather than through its OMEX file, may also change the master file
    // or result in several candidates, in which case the master file is flagged as such in the rebuilt OMEX file.

    const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_sedml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    file.childFileFromFileName('cellml_2.cellml').setContents(sedmlContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);

    file.childFileFromFileName('cellml_2.sedml').setContents(cellmlContents);

    omexFile.setContents(file.omexContents());

    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.cellml')), true);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.cellml')), true);
  });

  test('OMEX contents with several master file candidates', () => {
    // If several child files could be the master file, then the master file is flagged as such in the rebuilt OMEX
    // file, so that it remains the master file when the rebuilt OMEX file is loaded.

    let file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_sedml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    file.setChildFileContents('other.sedml', sedmlContents);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.sedml', 'cellml_2.cellml', 'other.sedml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    file.setChildFileContents('other.cellml', cellmlContents);

    omexFile.setContents(file.omexContents());

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'other.cellml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.cellml')), true);
  });

  test('OMEX contents with former master file', () => {
    // A simulation experiment description is written to the file from which it was created or, if that file is a CellML
    // file, to a new SED-ML file, even if that file is not the master file anymore. The file to which the simulation
    // experiment description is written then becomes the master file.

    const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));
    let document = new loc.SedDocument(file);

    file.setChildFileContents('simulation.sedml', sedmlContents);

    omexFile.setContents(file.omexContents(document));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'simulation.sedml', 'cellml_2.sedml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('cellml_2.sedml')), true);
    assert.deepStrictEqual(omexFile.childFileFromFileName('simulation.sedml').contents(), sedmlContents);
    assert.strictEqual(new TextDecoder().decode(omexFile.masterFile.contents()), document.serialise());

    document = new loc.SedDocument(file);

    file.setChildFileContents('other.sedml', sedmlContents);

    assert.strictEqual(file.masterFile, null);

    omexFile.setContents(file.omexContents(document));

    assert.deepStrictEqual([...omexFile.childFileNames], ['cellml_2.cellml', 'simulation.sedml', 'other.sedml']);
    assert.strictEqual(omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('simulation.sedml')), true);
    assert.deepStrictEqual(omexFile.childFileFromFileName('other.sedml').contents(), sedmlContents);
    assert.strictEqual(new TextDecoder().decode(omexFile.masterFile.contents()), document.serialise());
  });

  test('OMEX contents after setting contents', () => {
    // A simulation experiment description can still be written to the OMEX file from which it was created after the
    // contents of that OMEX file have been set (e.g. after having been saved), in which case it is always written to
    // the same file, which becomes the master file (again).

    const OUTPUT_END_TIME = 5.0;
    const OTHER_OUTPUT_END_TIME = 7.0;

    let file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_sedml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    let document = new loc.SedDocument(file);
    let simulation = document.simulations[0];

    for (const outputEndTime of [OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME]) {
      simulation.outputEndTime = outputEndTime;
      file.setContents(file.omexContents(document));

      assert.deepStrictEqual([...file.childFileNames], ['cellml_2.sedml', 'cellml_2.cellml']);
      assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);
      assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), document.serialise());
    }

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    document = new loc.SedDocument(file);
    simulation = document.simulations[0];

    const otherDocument = new loc.SedDocument(file);

    for (const outputEndTime of [OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME]) {
      simulation.outputEndTime = outputEndTime;
      file.setContents(file.omexContents(document));

      assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml']);
      assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);
      assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), document.serialise());
    }

    // Another simulation experiment description that was created from the same CellML file is written to its own SED-ML
    // file.

    file.setContents(file.omexContents(otherDocument));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml', 'cellml_2_1.sedml']);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2_1.sedml')), true);
    assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), otherDocument.serialise());

    file.setContents(file.omexContents(document));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml', 'cellml_2_1.sedml']);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);
    assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), document.serialise());
    assert.strictEqual(
      new TextDecoder().decode(file.childFileFromFileName('cellml_2_1.sedml').contents()),
      otherDocument.serialise()
    );

    // A simulation experiment description cannot be written to an OMEX file that doesn't have its original master file
    // anymore.

    file.setContents(utils.fileContents(utils.resourcePath('api/sed/unknown_direct_cellml_file.omex')));

    assert.strictEqual(file.omexContents(document).length, 0);
  });

  test('OMEX contents after releasing file', () => {
    // A simulation experiment description can still be written to the OMEX file from which it was created after that
    // OMEX file has been released and then retrieved again.

    let file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    file.delete();

    file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));
    file.setContents(file.omexContents(document));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml']);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2.sedml')), true);
    assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), document.serialise());
  });

  test('OMEX contents with added SED-ML file', () => {
    // A simulation experiment description that was created from a CellML file must not replace a SED-ML file that was
    // added since then, even if it has the name of the SED-ML file to which that description would have been written.

    const file = new loc.File(utils.resourcePath('api/sed/no_master_file_with_one_cellml_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const sedmlContents = utils.fileContents(utils.resourcePath('cellml_2.sedml'));
    const document = new loc.SedDocument(file);

    assert.notStrictEqual(file.omexContents(document).length, 0);

    file.setChildFileContents('cellml_2.sedml', sedmlContents);
    file.setContents(file.omexContents(document));

    assert.deepStrictEqual([...file.childFileNames], ['cellml_2.cellml', 'cellml_2.sedml', 'cellml_2_1.sedml']);
    assert.strictEqual(file.masterFile.isAliasOf(file.childFileFromFileName('cellml_2_1.sedml')), true);
    assert.deepStrictEqual(file.childFileFromFileName('cellml_2.sedml').contents(), sedmlContents);
    assert.strictEqual(new TextDecoder().decode(file.masterFile.contents()), document.serialise());
  });

  test('Updated OMEX file', () => {
    // Saving an OMEX file (e.g. after some of its simulation settings and the contents of its simulation.json file have
    // been changed in OpenCOR's Interactive view) must only change those simulation settings and child files, i.e.
    // everything else (e.g. data generators, outputs, and annotations) must be kept as is.

    const OUTPUT_END_TIME = 5.0;
    const MAXIMUM_STEP = 0.01;
    const ORIGINAL_OUTPUT_END_TIME = 3.0;
    const ORIGINAL_MAXIMUM_STEP = 0.0;

    const file = new loc.File(utils.resourcePath('api/file/dataset_157.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const cvode = simulation.odeSolver;
    const someContents = new TextEncoder().encode('Some contents.');

    simulation.outputEndTime = OUTPUT_END_TIME;
    cvode.maximumStep = MAXIMUM_STEP;
    file.setChildFileContents('simulation.json', someContents);

    const omexFile = new loc.File(utils.resourcePath('api/file/rebuilt.omex'));

    omexFile.setContents(file.omexContents(document));

    assert.deepStrictEqual(
      [...omexFile.childFileNames],
      [
        'fabbri_et_al_based_composite_SAN_model.sedml',
        'fabbri_et_al_based_composite_SAN_model.cellml',
        'simulation.json'
      ]
    );
    assert.strictEqual(
      omexFile.masterFile.isAliasOf(omexFile.childFileFromFileName('fabbri_et_al_based_composite_SAN_model.sedml')),
      true
    );
    assert.deepStrictEqual(
      omexFile.childFileFromFileName('fabbri_et_al_based_composite_SAN_model.cellml').contents(),
      file.childFileFromFileName('fabbri_et_al_based_composite_SAN_model.cellml').contents()
    );
    assert.deepStrictEqual(omexFile.childFileFromFileName('simulation.json').contents(), someContents);
    assert.strictEqual(new TextDecoder().decode(omexFile.masterFile.contents()), document.serialise());

    const rebuiltDocument = new loc.SedDocument(omexFile);
    const rebuiltSimulation = rebuiltDocument.simulations[0];
    const rebuiltCvode = rebuiltSimulation.odeSolver;

    assert.strictEqual(rebuiltSimulation.outputEndTime, OUTPUT_END_TIME);
    assert.strictEqual(rebuiltCvode.maximumStep, MAXIMUM_STEP);

    rebuiltSimulation.outputEndTime = ORIGINAL_OUTPUT_END_TIME;
    rebuiltCvode.maximumStep = ORIGINAL_MAXIMUM_STEP;

    assert.strictEqual(rebuiltDocument.serialise(), new loc.SedDocument(file).serialise());
  });

  test('Dataset 135', () => {
    doTestDataset(135, ['HumanSAN_Fabbri_Fantini_Wilders_Severi_2017.cellml']);
  });

  test('Dataset 157', () => {
    doTestDataset(157, [
      'fabbri_et_al_based_composite_SAN_model.cellml',
      'fabbri_et_al_based_composite_SAN_model.sedml'
    ]);
  });

  test('Remote virtual OMEX files', () => {
    // Two remote OMEX files that are not downloaded must not share their child files.

    const file135 = new loc.File(`${utils.REMOTE_BASE_PATH}/api/file/dataset_135.omex`);
    const file157 = new loc.File(`${utils.REMOTE_BASE_PATH}/api/file/dataset_157.omex`);

    file135.setContents(utils.fileContents(utils.resourcePath('api/file/dataset_135.omex')));
    file157.setContents(utils.fileContents(utils.resourcePath('api/file/dataset_157.omex')));

    assert.strictEqual(file135.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file157.type.value, loc.File.Type.OMEX_FILE.value);

    const simulationFile135 = file135.childFileFromFileName('simulation.json');
    const simulationFile157 = file157.childFileFromFileName('simulation.json');

    assert.notStrictEqual(simulationFile135, null);
    assert.notStrictEqual(simulationFile157, null);
    assert.strictEqual(simulationFile135.isAliasOf(simulationFile157), false);
    assert.strictEqual(
      new TextDecoder().decode(simulationFile135.contents()),
      utils.textFileContents(utils.resourcePath('api/file/dataset_135.json'))
    );
    assert.strictEqual(
      new TextDecoder().decode(simulationFile157.contents()),
      utils.textFileContents(utils.resourcePath('api/file/dataset_157.json'))
    );
  });

  test('OMEX file replaced with other contents', () => {
    // Replacing the contents of an OMEX file with some other contents must release its child files.

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));
    const fileManager = loc.FileManager.instance();

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(fileManager.fileCount, 3);

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    assert.strictEqual(file.type.value, loc.File.Type.CELLML_FILE.value);
    assert.strictEqual(file.hasChildFiles, false);
    assert.strictEqual(fileManager.fileCount, 1);
  });

  test('OMEX file with files outside of it', () => {
    // An OMEX file may reference files that are located outside of it (e.g. "../sibling.cellml" or even the OMEX file
    // itself), in which case they must be ignored rather than replace the contents of another managed file (or result
    // in an infinite recursion).

    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored."
      ]
    ];

    const sibling = new loc.File(utils.resourcePath('api/file/sibling.cellml'));
    const someContents = new TextEncoder().encode('Some contents.');

    sibling.setContents(someContents);

    const file = new loc.File(utils.resourcePath('api/file/entries_outside_of_archive.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.childFileCount, 1);
    assert.notStrictEqual(file.childFileFromFileName('model.cellml'), null);
    utils.assertIssues(loc, file, EXPECTED_ISSUES);
    assert.deepStrictEqual(sibling.contents(), someContents);
    assert.strictEqual(loc.FileManager.instance().fileCount, 3);
  });

  test('OMEX file with files outside of it through symbolic link', { skip: process.platform === 'win32' }, () => {
    // The files of an OMEX file are located in a directory which name is that of the OMEX file followed by ".contents".
    // If such a directory happens to exist and to be a symbolic link then the ".." components that follow it are kept
    // (see canonicalFileName()), but the files they refer to are still located outside of the OMEX file, so they must
    // still be ignored.
    // Note #1: a symbolic link usually requires some special privileges on Windows.
    // Note #2: our JavaScript bindings use a virtual file system, so a symbolic link is never followed (i.e. the ".."
    //          components are normalised lexically), but the result must be the same.

    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored."
      ]
    ];

    const dir = path.join(os.tmpdir(), 'libopencor_omex_file_with_files_outside_of_it_through_symbolic_link');

    fs.rmSync(dir, { recursive: true, force: true });
    fs.mkdirSync(path.join(dir, 'real'), { recursive: true });
    fs.mkdirSync(path.join(dir, 'cwd'), { recursive: true });
    fs.copyFileSync(
      utils.resourcePath('api/file/entries_outside_of_archive.omex'),
      path.join(dir, 'cwd/entries_outside_of_archive.omex')
    );
    fs.symlinkSync('../real', path.join(dir, 'cwd/entries_outside_of_archive.omex.contents'));

    const origDir = process.cwd();

    process.chdir(path.join(dir, 'cwd'));

    const file = new loc.File('entries_outside_of_archive.omex');

    file.setContents(utils.fileContents(file.path));

    process.chdir(origDir);

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.childFileCount, 1);
    assert.notStrictEqual(file.childFileFromFileName('model.cellml'), null);
    utils.assertIssues(loc, file, EXPECTED_ISSUES);
    assert.strictEqual(loc.FileManager.instance().fileCount, 2);

    fs.rmSync(dir, { recursive: true, force: true });
  });

  test('OMEX file with percent-encoded locations', () => {
    // A location is a URI reference, so it may be percent-encoded (e.g. "./my%20file.txt"), in which case the name of
    // its ZIP entry should be its decoded location (e.g. "my file.txt"), although some tools use the location itself
    // (e.g. "other%20file.txt"). Either way, a child file must have the contents of its ZIP entry and be retrievable
    // using either its location or its file name.
    // Note: the ZIP entry for "./my%2520file.txt" is "my%20file.txt", so it must not be used for "./my%20file.txt".

    const LOCATIONS_AND_FILE_NAMES = [
      ['./file.txt', 'file.txt'],
      ['./my%20file.txt', 'my file.txt'],
      ['./my%2520file.txt', 'my%20file.txt'],
      ['./other%20file.txt', 'other file.txt']
    ];

    const file = new loc.File(utils.resourcePath('api/file/percent_encoded_locations.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.hasIssues, false);
    assert.strictEqual(file.childFileCount, LOCATIONS_AND_FILE_NAMES.length);

    for (const [i, [location, fileName]] of LOCATIONS_AND_FILE_NAMES.entries()) {
      const childFile = file.childFileFromFileName(location);

      assert.notStrictEqual(childFile, null);
      assert.strictEqual(file.childFileNames.get(i), location);
      assert.strictEqual(file.childFile(i).isAliasOf(childFile), true);
      assert.strictEqual(file.childFileFromFileName(fileName).isAliasOf(childFile), true);
      assert.strictEqual(new TextDecoder().decode(childFile.contents()), fileName);
    }
  });

  test('OMEX file with non-UTF-8 locations', () => {
    // A location may get percent-decoded to a file name that is not valid UTF-8 (e.g. "./%FF.txt" gets decoded to
    // "\xFF.txt") or that has a character outside of the Basic Multilingual Plane (e.g. "./%F0%9F%98%80.txt" gets
    // decoded to an emoji), which must not result in an exception being thrown. Either way, a child file must have the
    // contents of its ZIP entry and be retrievable using either its location or its file name.
    // Note: the contents of a ZIP entry is the location of its child file.

    const LOCATIONS_AND_FILE_NAMES = [
      ['./%FF.txt', '\udcff.txt'],
      ['./%F0%9F%98%80.txt', '\u{1f600}.txt']
    ];

    const file = new loc.File(utils.resourcePath('api/file/non_utf8_locations.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.hasIssues, false);
    assert.strictEqual(file.childFileCount, LOCATIONS_AND_FILE_NAMES.length);

    for (const [i, [location, fileName]] of LOCATIONS_AND_FILE_NAMES.entries()) {
      const childFile = file.childFileFromFileName(location);

      assert.notStrictEqual(childFile, null);
      assert.strictEqual(file.childFileNames.get(i), location);
      assert.strictEqual(file.childFile(i).isAliasOf(childFile), true);
      assert.strictEqual(file.childFileFromFileName(fileName).isAliasOf(childFile), true);
      assert.strictEqual(childFile.fileName.endsWith(fileName), true);
      assert.strictEqual(new TextDecoder().decode(childFile.contents()), location);
    }
  });

  test('OMEX file with duplicate locations', () => {
    // Different locations may refer to the same file (e.g. "./my%20file.txt" and "./my file.txt", or "./file.txt" and
    // "file.txt"), in which case only the first one is kept and the other ones are ignored. The ignored locations can,
    // however, still be used to retrieve the child file since they refer to the same file.

    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file 'file.txt' is the same as the file './file.txt'. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file './my file.txt' is the same as the file './my%20file.txt'. It has been ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "OMEX file: the file './other%20file.txt' is the same as the file './other file.txt'. It has been ignored."
      ]
    ];
    const LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS = [
      ['./file.txt', 'file.txt', 'file.txt'],
      ['./my%20file.txt', 'my file.txt', './my file.txt'],
      ['./other file.txt', 'other file.txt', './other%20file.txt']
    ];

    const file = new loc.File(utils.resourcePath('api/file/duplicate_locations.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    utils.assertIssues(loc, file, EXPECTED_ISSUES);
    assert.strictEqual(file.childFileCount, LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS.length);

    for (const [i, [location, fileName, duplicateLocation]] of LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS.entries()) {
      const childFile = file.childFileFromFileName(location);

      assert.notStrictEqual(childFile, null);
      assert.strictEqual(file.childFileNames.get(i), location);
      assert.strictEqual(file.childFile(i).isAliasOf(childFile), true);
      assert.strictEqual(file.childFileFromFileName(fileName).isAliasOf(childFile), true);
      assert.strictEqual(file.childFileFromFileName(duplicateLocation).isAliasOf(childFile), true);
      assert.strictEqual(new TextDecoder().decode(childFile.contents()), fileName);
    }

    assert.strictEqual(loc.FileManager.instance().fileCount, 4);
  });

  test('OMEX file with self-referencing locations', () => {
    // Locations that refer to the OMEX file itself (e.g. ".", "./", or "/") are not child files of the OMEX file.

    const file = new loc.File(utils.resourcePath('api/file/self_referencing_locations.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.type.value, loc.File.Type.OMEX_FILE.value);
    assert.strictEqual(file.hasIssues, false);
    assert.strictEqual(file.childFileCount, 1);
    assert.strictEqual(file.childFileNames.get(0), './file.txt');
    assert.strictEqual(new TextDecoder().decode(file.childFile(0).contents()), 'file.txt');
    assert.strictEqual(file.childFileFromFileName('./'), null);
    assert.strictEqual(file.childFileFromFileName('/'), null);
    assert.strictEqual(loc.FileManager.instance().fileCount, 2);
  });
});
