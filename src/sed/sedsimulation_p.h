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

#include "sedbase_p.h"

#include "utils.h"

#include "libopencor/sedsimulation.h"

#include <tuple>

namespace libsedml {
class SedDocument;
class SedSimulation;
} // namespace libsedml

namespace libOpenCOR {

class SedSimulation::Impl: public SedBase::Impl
{
public:
    SolverOdePtr mOdeSolver;
    SolverNlaPtr mNlaSolver;

    SolverPtr mSedmlAlgorithmSolver;
    StringStringMap mSedmlAlgorithmProperties;

    SolverPtr mSedmlLegacyNlaSolver;
    StringStringMap mSedmlLegacyNlaSolverProperties;

    explicit Impl(const SedDocumentPtr &pDocument);

    bool isValid(const SedModelPtr &pModel, const SedUniformTimeCoursePtr &pUniformTimeCourse);

    const SolverOdePtr &odeSolver() const;
    void setOdeSolver(const SolverOdePtr &pOdeSolver);

    const SolverNlaPtr &nlaSolver() const;
    void setNlaSolver(const SolverNlaPtr &pNlaSolver);

    void serialise(xmlNodePtr pNode) const override;

    static bool isDifferent(double pValue, double pSedmlValue);

    std::tuple<SolverPtr, StringStringMap> algorithmSolver() const;

    void keepTrackOfSedmlAlgorithm();
    void keepTrackOfSedmlLegacyNlaSolver();

    bool hasUnchangedSedmlLegacyNlaSolver() const;

    std::string sedmlNlaAlgorithm() const;

    void updateSedmlAlgorithm(libsedml::SedSimulation *pSedmlSimulation) const;
    void updateSedmlLegacyNlaSolver(libsedml::SedSimulation *pSedmlSimulation) const;

    virtual libsedml::SedSimulation *createSedmlSimulation(libsedml::SedDocument *pSedmlDocument) const = 0;

    virtual void updateSedmlSimulation(libsedml::SedSimulation *pSedmlSimulation) const;
};

} // namespace libOpenCOR
