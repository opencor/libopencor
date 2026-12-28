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

#pragma once

#include "sedabstracttask_p.h"

#include "libopencor/sedtask.h"

namespace libOpenCOR {

class SedTask::Impl: public SedAbstractTask::Impl
{
public:
    SedModelPtr mModel;
    SedSimulationPtr mSimulation;

    // Note: our model and simulation when our document was populated from a SED-ML file, so that we can tell whether
    //       they have changed since then.

    SedModelPtr mSedmlModel;
    SedSimulationPtr mSedmlSimulation;

    explicit Impl(const SedDocumentPtr &pDocument, const SedModelPtr &pModel, const SedSimulationPtr &pSimulation);

    bool isValid() override;

    const SedModelPtr &model() const;
    void setModel(const SedModelPtr &pModel);

    const SedSimulationPtr &simulation() const;
    void setSimulation(const SedSimulationPtr &pSimulation);

    void serialise(xmlNodePtr pNode) const override;
};

} // namespace libOpenCOR
