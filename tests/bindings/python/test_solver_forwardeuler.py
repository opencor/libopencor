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
            "Task instance | Forward Euler: the step cannot be equal to 0. It must be greater than 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverForwardEuler()

    solver.step = STEP

    simulation.ode_solver = solver

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_solve():
    STEP = 0.0123
    STATE_VALUES = [-63.787727, 0.134748, 0.984255, 0.741178]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [49.723292, -0.127811, -0.051436, 0.09812]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.952418,
        -823.361177,
        789.590304,
        3.960664,
        0.115617,
        0.002884,
        0.967035,
        0.54037,
        0.056315,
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
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverForwardEuler()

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
    STATE_VALUES = [-63.86285, 0.134946, 0.984315, 0.741021]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [49.719825, -0.128045, -0.051096, 0.098444]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.974955,
        -823.479865,
        789.734995,
        3.967708,
        0.115136,
        0.002873,
        0.967273,
        0.541106,
        0.056262,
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
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = loc.SolverForwardEuler()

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
