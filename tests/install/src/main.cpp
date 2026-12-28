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

#include <iostream>
#include <libopencor>

int main()
{
    // Output the version of libOpenCOR.

    std::cout << "---[ libOpenCOR version information ]---\n";
    std::cout << "\n";
    std::cout << "Version:        " << libOpenCOR::version() << "\n";
    std::cout << "Version string: " << libOpenCOR::versionString() << "\n";

    // Load an OMEX file from GitHub and output some information about it.

    auto file {libOpenCOR::File::create("https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.omex")};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

    simulation->setOutputEndTime(5.0);
    simulation->setNumberOfSteps(500);

    auto instance {document->instantiate()};

    instance->run();

    const auto &instanceTask {instance->tasks()[0]};

    std::cout << "\n";
    std::cout << "---[ File information ]---\n";
    std::cout << "\n";
    std::cout << "URL: " << file->url() << "\n";
    std::cout << "Number of:\n";
    std::cout << " - States and rates:    " << instanceTask->stateCount() << "\n";
    std::cout << " - Constants:           " << instanceTask->constantCount() << "\n";
    std::cout << " - Computed constants:  " << instanceTask->computedConstantCount() << "\n";
    std::cout << " - Algebraic variables: " << instanceTask->algebraicVariableCount() << "\n";

    // Output the results of the simulation.

    std::cout << "\n";
    std::cout << "---[ Simulation results ]---\n";
    std::cout << "\n";
    std::cout << instanceTask->voiName() << " (" << instanceTask->voiUnit() << ")";

    for (size_t i {0}; i < instanceTask->stateCount(); ++i) {
        std::cout << "," << instanceTask->stateName(i) << " (" << instanceTask->stateUnit(i) << ")";
    }

    for (size_t i {0}; i < instanceTask->rateCount(); ++i) {
        std::cout << "," << instanceTask->rateName(i) << " (" << instanceTask->rateUnit(i) << ")";
    }

    for (size_t i {0}; i < instanceTask->constantCount(); ++i) {
        std::cout << "," << instanceTask->constantName(i) << " (" << instanceTask->constantUnit(i) << ")";
    }

    for (size_t i {0}; i < instanceTask->computedConstantCount(); ++i) {
        std::cout << "," << instanceTask->computedConstantName(i) << " (" << instanceTask->computedConstantUnit(i) << ")";
    }

    for (size_t i {0}; i < instanceTask->algebraicVariableCount(); ++i) {
        std::cout << "," << instanceTask->algebraicVariableName(i) << " (" << instanceTask->algebraicVariableUnit(i) << ")";
    }

    std::cout << "\n";

    for (size_t j {0}; j < instanceTask->voi().size(); ++j) {
        std::cout << instanceTask->voi()[j];

        for (size_t i {0}; i < instanceTask->stateCount(); ++i) {
            std::cout << "," << instanceTask->state(i)[j];
        }

        for (size_t i {0}; i < instanceTask->rateCount(); ++i) {
            std::cout << "," << instanceTask->rate(i)[j];
        }

        for (size_t i {0}; i < instanceTask->constantCount(); ++i) {
            std::cout << "," << instanceTask->constant(i)[j];
        }

        for (size_t i {0}; i < instanceTask->computedConstantCount(); ++i) {
            std::cout << "," << instanceTask->computedConstant(i)[j];
        }

        for (size_t i {0}; i < instanceTask->algebraicVariableCount(); ++i) {
            std::cout << "," << instanceTask->algebraicVariable(i)[j];
        }

        std::cout << "\n";
    }

    return 0;
}
