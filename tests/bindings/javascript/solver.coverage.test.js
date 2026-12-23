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

test.describe('Solver coverage tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('ODE changes', () => {
    const EXPECTED_INSTANTIATION_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "Task instance | Change attribute: the variable of integration 'time' in component 'environment' cannot be changed. Only state variables and constants can be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task instance | Change attribute: the variable 'X' in component 'membrane' could not be found and therefore could not be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task instance | Change attribute: the computed constant 'E_Na' in component 'sodium_channel' cannot be changed. Only state variables and constants can be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task instance | Change attribute: the algebraic variable 'i_Stim' in component 'membrane' cannot be changed. Only state variables and constants can be changed."
      ]
    ];
    const EXPECTED_RUN_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the variable of integration 'time' in component 'environment' cannot be changed. Only state variables and constants can be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the variable 'X' in component 'membrane' could not be found and therefore could not be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the computed constant 'E_Na' in component 'sodium_channel' cannot be changed. Only state variables and constants can be changed."
      ],
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the algebraic variable 'i_Stim' in component 'membrane' cannot be changed. Only state variables and constants can be changed."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode_sed_changes.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_INSTANTIATION_ISSUES);

    // Running our instance should report the same issues, but our changes that could not be applied should have been
    // ignored rather than prevent our instance from being run, i.e. our change that could be applied should have been
    // applied.

    assert.ok(instance.run() > 0.0);
    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateName(0), 'membrane/V');
    assert.strictEqual(instanceTask.state(0)[0], 3.0);

    // Running our instance again should report the same issues (rather than accumulate them).

    assert.ok(instance.run() > 0.0);
    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);

    // Instantiating our document again should report the same issues (rather than accumulate them).

    const otherInstance = document.instantiate();

    assertIssues(loc, otherInstance, EXPECTED_INSTANTIATION_ISSUES);

    assert.ok(otherInstance.run() > 0.0);
    assertIssues(loc, otherInstance, EXPECTED_RUN_ISSUES);
  });

  test('Algebraic changes', () => {
    // We want to solve a system of three unknowns:
    // Variables:
    //  • a: 0
    //  • x: 1 ->  3
    //  • y: 1 -> -5
    //  • z: 1 ->  7
    // Equations:
    //  • k = a
    //  •  x +  y +  z +  k =  5
    //  • 6x - 4y + 5z - 3k = 73
    //  • 5x + 2y + 2z - 5k = 19
    //
    // When a = 0, we have:
    //  • x =  3
    //  • y = -5
    //  • z =  7
    // but our SED-ML file has a change attribute that sets a to 13, so we should now have:
    //  • x =  100/3  =  33.333333333333336
    //  • y = -356/27 = -13.185185185185185
    //  • z = -760/27 = -28.148148148148145

    const file = new loc.File(utils.resourcePath('api/solver/algebraic_sed_changes.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    const ABS_TOL = 1e-5;

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateCount, 0);
    assert.strictEqual(instanceTask.rateCount, 0);
    assert.strictEqual(instanceTask.constantCount, 1);
    assert.strictEqual(instanceTask.computedConstantCount, 1);
    assert.strictEqual(instanceTask.algebraicVariableCount, 3);

    assertValue(instanceTask.algebraicVariable(0)[0], -28.14815, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(1)[0], -13.18519, ABS_TOL);
    assertValue(instanceTask.algebraicVariable(2)[0], 33.33333, ABS_TOL);
  });

  test('Solver to string', () => {
    // Note: this has no C++ or Python equivalent since a solver can only be converted to its name in JavaScript.

    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    assert.strictEqual(solver.toString(), 'CVODE');
  });
});
