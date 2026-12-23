# Copyright libOpenCOR contributors.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http:#www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.


import libopencor as loc
import pytest
import utils
from utils import assert_issues


def test_ode_changes():
    EXPECTED_INSTANTIATION_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "Task instance | Change attribute: the variable of integration 'time' in component 'environment' cannot be changed. Only state variables and constants can be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task instance | Change attribute: the variable 'X' in component 'membrane' could not be found and therefore could not be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task instance | Change attribute: the computed constant 'E_Na' in component 'sodium_channel' cannot be changed. Only state variables and constants can be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task instance | Change attribute: the algebraic variable 'i_Stim' in component 'membrane' cannot be changed. Only state variables and constants can be changed.",
        ],
    ]
    EXPECTED_RUN_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the variable of integration 'time' in component 'environment' cannot be changed. Only state variables and constants can be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the variable 'X' in component 'membrane' could not be found and therefore could not be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the computed constant 'E_Na' in component 'sodium_channel' cannot be changed. Only state variables and constants can be changed.",
        ],
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the algebraic variable 'i_Stim' in component 'membrane' cannot be changed. Only state variables and constants can be changed.",
        ],
    ]

    file = loc.File(utils.resource_path("api/solver/ode_sed_changes.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_INSTANTIATION_ISSUES)

    # Running our instance should report the same issues, but our changes that could not be applied should have been
    # ignored rather than prevent our instance from being run, i.e. our change that could be applied should have been
    # applied.

    assert instance.run() > 0.0
    assert_issues(instance, EXPECTED_RUN_ISSUES)

    instance_task = instance.tasks[0]

    assert instance_task.state_name(0) == "membrane/V"
    assert instance_task.state(0)[0] == 3.0

    # Running our instance again should report the same issues (rather than accumulate them).

    assert instance.run() > 0.0
    assert_issues(instance, EXPECTED_RUN_ISSUES)

    # Instantiating our document again should report the same issues (rather than accumulate them).

    other_instance = document.instantiate()

    assert_issues(other_instance, EXPECTED_INSTANTIATION_ISSUES)

    assert other_instance.run() > 0.0
    assert_issues(other_instance, EXPECTED_RUN_ISSUES)


def test_algebraic_changes():
    # We want to solve a system of three unknowns:
    # Variables:
    #  • a: 0
    #  • x: 1 ->  3
    #  • y: 1 -> -5
    #  • z: 1 ->  7
    # Equations:
    #  • k = a
    #  •  x +  y +  z +  k =  5
    #  • 6x - 4y + 5z - 3k = 73
    #  • 5x + 2y + 2z - 5k = 19
    #
    # When a = 0, we have:
    #  • x =  3
    #  • y = -5
    #  • z =  7
    # but our SED-ML file has a change attribute that sets a to 13, so we should now have:
    #  • x =  100/3  =  33.333333333333336
    #  • y = -356/27 = -13.185185185185185
    #  • z = -760/27 = -28.148148148148145

    file = loc.File(utils.resource_path("api/solver/algebraic_sed_changes.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.run()

    ABS_TOL = 1e-05

    instance_task = instance.tasks[0]

    assert instance_task.state_count == 0
    assert instance_task.rate_count == 0
    assert instance_task.constant_count == 1
    assert instance_task.computed_constant_count == 1
    assert instance_task.algebraic_variable_count == 3

    assert instance_task.algebraic_variable(0)[0] == pytest.approx(
        -28.14815, abs=ABS_TOL
    )
    assert instance_task.algebraic_variable(1)[0] == pytest.approx(
        -13.18519, abs=ABS_TOL
    )
    assert instance_task.algebraic_variable(2)[0] == pytest.approx(
        33.33333, abs=ABS_TOL
    )


def test_solver_repr():
    # Note: this has no C++ or JavaScript equivalent since a solver has no representation in C++ or JavaScript.

    file = loc.File(utils.resource_path("cellml_2.omex"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    assert repr(solver) == 'Solver(name="CVODE")'
