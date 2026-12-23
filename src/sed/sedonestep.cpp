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

#include "sedonestep_p.h"

#include "utils.h"

#include "sedml/SedDocument.h"

#include "sedml/SedOneStep.h"

#include <memory>

namespace libOpenCOR {

SedOneStep::Impl::Impl(const SedDocumentPtr &pDocument)
    : SedSimulation::Impl(pDocument)
{
}

double SedOneStep::Impl::step() const
{
    return mStep;
}

void SedOneStep::Impl::setStep(double pStep)
{
    mStep = pStep;
}

void SedOneStep::Impl::serialise(xmlNodePtr pNode) const
{
    auto *node {xmlNewNode(nullptr, toConstXmlCharPtr("oneStep"))};

    SedSimulation::Impl::serialise(node);

    xmlNewProp(node, toConstXmlCharPtr("step"), toConstXmlCharPtr(toString(mStep)));

    xmlAddChild(pNode, node);
}

void SedOneStep::Impl::updateSedmlSimulation(libsedml::SedSimulation *pSedmlSimulation) const
{
    // Update the step of the given libSEDML one-step simulation, but only if it is different, so that an attribute that
    // was not set doesn't get set.

    SedSimulation::Impl::updateSedmlSimulation(pSedmlSimulation);

    auto *sedmlOneStep {static_cast<libsedml::SedOneStep *>(pSedmlSimulation)};

    if (isDifferent(mStep, sedmlOneStep->getStep())) {
        sedmlOneStep->setStep(mStep);
    }
}

libsedml::SedSimulation *SedOneStep::Impl::createSedmlSimulation(libsedml::SedDocument *pSedmlDocument) const
{
    return pSedmlDocument->createOneStep();
}

SedOneStep::SedOneStep(const SedDocumentPtr &pDocument)
    : SedSimulation(std::make_unique<Impl>(pDocument))
{
}

SedOneStep::~SedOneStep() = default;

SedOneStep::Impl *SedOneStep::pimpl()
{
    return reinterpret_cast<SedOneStep::Impl *>(SedSimulation::pimpl());
}

const SedOneStep::Impl *SedOneStep::pimpl() const
{
    return static_cast<const Impl *>(SedSimulation::pimpl());
}

SedOneStepPtr SedOneStep::create(const SedDocumentPtr &pDocument)
{
    return SedOneStepPtr {new SedOneStep {pDocument}};
}

double SedOneStep::step() const
{
    return pimpl()->step();
}

void SedOneStep::setStep(double pStep)
{
    pimpl()->setStep(pStep);
}

} // namespace libOpenCOR
