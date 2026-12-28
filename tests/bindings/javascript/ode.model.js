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

import { assertValues } from './utils.js';

export function run(
  document,
  stateValues,
  stateAbsTols,
  rateValues,
  rateAbsTols,
  constantValues,
  constantAbsTols,
  computedConstantValues,
  computedConstantAbsTols,
  algebraicValues,
  algebraicAbsTols
) {
  const OUTPUT_END_TIME = 50.0;
  const NUMBER_OF_STEPS = 50000;

  const simulation = document.simulations[0];

  simulation.outputEndTime = OUTPUT_END_TIME;
  simulation.numberOfSteps = NUMBER_OF_STEPS;

  const instance = document.instantiate();

  instance.run();

  const instanceTask = instance.tasks[0];

  assertValues(
    instanceTask,
    13000,
    stateValues,
    stateAbsTols,
    rateValues,
    rateAbsTols,
    constantValues,
    constantAbsTols,
    computedConstantValues,
    computedConstantAbsTols,
    algebraicValues,
    algebraicAbsTols
  );
}
