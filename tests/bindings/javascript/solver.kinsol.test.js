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
import { assertIssues, assertValue } from './utils.js';

const loc = await libOpenCOR();

test.describe('Solver KINSOL tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('Maximum number of iterations value with invalid number', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the maximum number of iterations cannot be equal to 0. It must be greater than 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.maximumNumberOfIterations = 0;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and upper half-bandwidth value with number too small', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 2.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/nla2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    solver.upperHalfBandwidth = -1;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and upper half-bandwidth value with number too big', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the upper half-bandwidth cannot be equal to 1. It must be between 0 and 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    solver.upperHalfBandwidth = 1;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and lower half-bandwidth value with number too small', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the lower half-bandwidth cannot be equal to -1. It must be between 0 and 2.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/nla2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    solver.lowerHalfBandwidth = -1;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and lower half-bandwidth value with number too big', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the lower half-bandwidth cannot be equal to 1. It must be between 0 and 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    solver.lowerHalfBandwidth = 1;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  const ABS_TOL = 1e-5;

  function expectNla1Solution(instanceTask) {
    assert.strictEqual(instanceTask.stateCount, 0);
    assert.strictEqual(instanceTask.rateCount, 0);
    assert.strictEqual(instanceTask.constantCount, 0);
    assert.strictEqual(instanceTask.computedConstantCount, 0);
    assert.strictEqual(instanceTask.algebraicVariableCount, 2);

    assertValue(instanceTask.algebraicVariable(0)[0], 3.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(1)[0], 7.0, ABS_TOL);
  }

  function expectNla2Solution(instanceTask) {
    assert.strictEqual(instanceTask.stateCount, 0);
    assert.strictEqual(instanceTask.rateCount, 0);
    assert.strictEqual(instanceTask.constantCount, 0);
    assert.strictEqual(instanceTask.computedConstantCount, 0);
    assert.strictEqual(instanceTask.algebraicVariableCount, 3);

    assertValue(instanceTask.algebraicVariable(0)[0], 7.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(1)[0], -5.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(2)[0], 3.0, ABS_TOL);
  }

  test('Solve', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    expectNla1Solution(instance.tasks[0]);
  });

  test('Solve with banded linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    solver.upperHalfBandwidth = 2;
    solver.lowerHalfBandwidth = 2;

    const instance = document.instantiate();

    instance.run();

    expectNla2Solution(instance.tasks[0]);
  });

  test('Solve with GMRES linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.GMRES;

    const instance = document.instantiate();

    instance.run();

    expectNla1Solution(instance.tasks[0]);
  });

  test('Solve with BiCGStab linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BICGSTAB;

    const instance = document.instantiate();

    instance.run();

    expectNla2Solution(instance.tasks[0]);
  });

  test('Solve with TFQMR linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla1.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.TFQMR;

    const instance = document.instantiate();

    instance.run();

    expectNla1Solution(instance.tasks[0]);
  });

  test('Solve with different system sizes', () => {
    const file = new loc.File(utils.resourcePath('api/solver/nla3.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateCount, 0);
    assert.strictEqual(instanceTask.rateCount, 0);
    assert.strictEqual(instanceTask.constantCount, 0);
    assert.strictEqual(instanceTask.computedConstantCount, 0);
    assert.strictEqual(instanceTask.algebraicVariableCount, 5);

    assertValue(instanceTask.algebraicVariable(0)[0], 1.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(1)[0], 2.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(2)[0], 7.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(3)[0], -5.0, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(4)[0], 3.0, ABS_TOL);
  });
});
