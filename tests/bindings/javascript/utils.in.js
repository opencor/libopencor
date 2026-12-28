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
import { setMaxListeners } from 'node:events';
import { readFileSync } from 'node:fs';

setMaxListeners(Infinity);

export const RESOURCE_LOCATION = '@CMAKE_SOURCE_DIR@/tests/res';

export const REMOTE_BASE_PATH = 'https://raw.githubusercontent.com/opencor/libopencor/master/tests/res';
export const REMOTE_FILE = 'https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml';

export function normaliseDescription(description) {
  // Normalise the value of any time (t = ...) and step size (h = ...) in the given description so that differences at
  // the last few significant digits are ignored. Indeed, the exact value of a time or step size can vary slightly
  // depending on the platform and the CPU used to generate the model code.

  return description.replace(
    /([th] = )([-+0-9.eE]+)/g,
    (_match, prefix, value) => prefix + Number(value).toPrecision(6)
  );
}

export function assertIssues(loc, logger, expectedIssues) {
  const issues = logger.issues;

  assert.strictEqual(issues.length, expectedIssues.length);

  for (const [i, issue] of Array.from(issues).entries()) {
    assert.strictEqual(issue.type.value, expectedIssues[i][0].value);
    assert.strictEqual(normaliseDescription(issue.description), normaliseDescription(expectedIssues[i][1]));

    if (issue.type === loc.Issue.Type.ERROR) {
      assert.strictEqual(issue.typeAsString, 'Error');
    } else {
      assert.strictEqual(issue.typeAsString, 'Warning');
    }
  }
}

export function assertValue(value, expectedValue, absTol) {
  if (Math.abs(expectedValue) === Infinity) {
    assert.strictEqual(Math.abs(value), Infinity);
  } else if (Number.isNaN(expectedValue)) {
    assert.ok(Number.isNaN(value));
  } else {
    assert.ok(Math.abs(value - expectedValue) <= absTol, `${value} is not within ${absTol} of ${expectedValue}`);
  }
}

export function assertValues(
  instanceTask,
  index,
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
  for (let i = 0; i < instanceTask.stateCount; ++i) {
    assertValue(instanceTask.state(i)[index], stateValues[i], stateAbsTols[i]);
  }

  for (let i = 0; i < instanceTask.rateCount; ++i) {
    assertValue(instanceTask.rate(i)[index], rateValues[i], rateAbsTols[i]);
  }

  for (let i = 0; i < instanceTask.constantCount; ++i) {
    assertValue(instanceTask.constant(i)[index], constantValues[i], constantAbsTols[i]);
  }

  for (let i = 0; i < instanceTask.computedConstantCount; ++i) {
    assertValue(instanceTask.computedConstant(i)[index], computedConstantValues[i], computedConstantAbsTols[i]);
  }

  for (let i = 0; i < instanceTask.algebraicVariableCount; ++i) {
    assertValue(instanceTask.algebraicVariable(i)[index], algebraicValues[i], algebraicAbsTols[i]);
  }
}

export function resourcePath(resourceRelativePath = '') {
  return `${RESOURCE_LOCATION}/${resourceRelativePath}`;
}

export function fileContents(filePath) {
  return Uint8Array.from(readFileSync(filePath));
}

export function textFileContents(filePath) {
  return readFileSync(filePath, 'utf8').replace(/\r\n/g, '\n');
}
