# Copyright libOpenCOR contributors.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.


import libopencor as loc
import ode_model
import utils
from utils import assert_issues


def test_step_value_with_invalid_number():
    STEP = 0.0
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | Heun: the step cannot be equal to 0. It must be greater than 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverHeun()

    solver.step = STEP

    simulation.ode_solver = solver

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_solve():
    STEP = 0.0123
    STATE_VALUES = [-63.691259, 0.134516, 0.984133, 0.74137]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [49.668883, -0.127533, -0.051692, 0.097711]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.923478,
        -823.166811,
        789.421406,
        3.951622,
        0.116239,
        0.002898,
        0.966726,
        0.539425,
        0.056383,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverHeun()

    solver.step = STEP

    simulation.ode_solver = solver

    ode_model.run(
        document,
        STATE_VALUES,
        STATE_ABS_TOLS,
        RATE_VALUES,
        RATE_ABS_TOLS,
        CONSTANT_VALUES,
        CONSTANT_ABS_TOLS,
        COMPUTED_CONSTANT_VALUES,
        COMPUTED_CONSTANT_ABS_TOLS,
        ALGEBRAIC_VALUES,
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_several_steps_per_output_point():
    # Note: the output interval is 0.001, hence our step means that we have several steps per output point.

    STEP = 0.00023
    STATE_VALUES = [-63.858008, 0.134937, 0.984305, 0.74103]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [49.712176, -0.128033, -0.051093, 0.098423]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.973503,
        -823.467764,
        789.729091,
        3.967254,
        0.115167,
        0.002874,
        0.967258,
        0.541059,
        0.056266,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverHeun()

    solver.step = STEP

    simulation.ode_solver = solver

    ode_model.run(
        document,
        STATE_VALUES,
        STATE_ABS_TOLS,
        RATE_VALUES,
        RATE_ABS_TOLS,
        CONSTANT_VALUES,
        CONSTANT_ABS_TOLS,
        COMPUTED_CONSTANT_VALUES,
        COMPUTED_CONSTANT_ABS_TOLS,
        ALGEBRAIC_VALUES,
        ALGEBRAIC_ABS_TOLS,
    )
