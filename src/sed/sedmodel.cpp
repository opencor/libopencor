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

#include "file_p.h"
#include "sedchange_p.h"
#include "seddocument_p.h"
#include "sedmodel_p.h"

#include "utils.h"

#include "sedml/SedModel.h"

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

namespace libOpenCOR {

static constexpr auto ID_PREFIX {"model"};

SedModel::Impl::Impl(const SedDocumentPtr &pDocument, const FilePtr &pFile)
    : SedBase::Impl(pDocument, ID_PREFIX)
    , mFile(pFile)
{
}

const FilePtr &SedModel::Impl::file() const
{
    return mFile;
}

bool SedModel::Impl::isValid()
{
    // Reset our issues so that they are not reported again should we be validated again.

    removeAllIssues();

    // Make sure that the CellML file is valid.

    const auto &cellmlFile {mFile->pimpl()->mCellmlFile};

    switch (cellmlFile->type()) {
    case libcellml::AnalyserModel::Type::UNKNOWN:
        // The model is unknown which either means that it doesn't contain any variables (i.e. it is empty as far as we
        // are concerned) or its imports couldn't be resolved (in which case the CellML file's issues already tell us
        // what is wrong).

        if (!cellmlFile->hasErrors()) {
            addError("The CellML file is empty.");
        }

        break;
    case libcellml::AnalyserModel::Type::INVALID:
        addError("The CellML file is invalid.");

        break;
    case libcellml::AnalyserModel::Type::OVERCONSTRAINED:
        addError("The CellML file is overconstrained.");

        break;
    case libcellml::AnalyserModel::Type::UNDERCONSTRAINED:
        addError("The CellML file is underconstrained.");

        break;
    case libcellml::AnalyserModel::Type::UNSUITABLY_CONSTRAINED:
        addError("The CellML file is unsuitably constrained.");

        break;
    default: // libcellml::AnalyserModel::Type::ALGEBRAIC,
             // libcellml::AnalyserModel::Type::DAE,
             // libcellml::AnalyserModel::Type::NLA, or
             // libcellml::AnalyserModel::Type::ODE.
        break;
    }

    addIssues(cellmlFile, "CellML");

    return !hasErrors();
}

bool SedModel::Impl::hasChanges() const
{
    return !mChanges.empty();
}

size_t SedModel::Impl::changeCount() const
{
    return mChanges.size();
}

const SedChangePtrs &SedModel::Impl::changes() const
{
    return mChanges;
}

const SedChangePtr &SedModel::Impl::change(size_t pIndex) const
{
    static const SedChangePtr NO_SED_CHANGE_PTR;

    if (pIndex >= mChanges.size()) {
        return NO_SED_CHANGE_PTR;
    }

    return mChanges[pIndex];
}

bool SedModel::Impl::addChange(const SedChangePtr &pChange)
{
    if (pChange == nullptr) {
        return false;
    }

    auto change {std::ranges::find_if(mChanges, [&pChange](const auto &pExistingChange) {
        return pExistingChange == pChange;
    })};

    if (change != mChanges.end()) {
        return false;
    }

    mChanges.push_back(pChange);

    return true;
}

bool SedModel::Impl::removeChange(const SedChangePtr &pChange)
{
    auto change {std::ranges::find_if(mChanges, [&pChange](const auto &pExistingChange) {
        return pExistingChange == pChange;
    })};

    if (change != mChanges.end()) {
        mChanges.erase(change);

        return true;
    }

    return false;
}

bool SedModel::Impl::removeAllChanges()
{
    if (!hasChanges()) {
        return false;
    }

    while (!mChanges.empty()) {
        removeChange(mChanges.front());
    }

    return true;
}

std::string SedModel::Impl::source(const std::string &pBasePath, const std::string &pOmexLocation) const
{
    // Return the source of our file, which is relative to the given base path, if possible. However, if we are given the
    // location of an OMEX file and our file is not located within it, then our source must be absolute. Indeed, a
    // relative source would depend on where the OMEX file is, so it would not be valid anymore if the OMEX file were to
    // be saved or moved somewhere else.

    const auto &path {mFile->path()};

    return uriReference(path, path.starts_with(pOmexLocation) ? pBasePath : std::string {});
}

void SedModel::Impl::serialiseModel(xmlNodePtr pNode, const std::string &pBasePath, const std::string &pOmexLocation) const
{
    auto *node {xmlNewNode(nullptr, toConstXmlCharPtr("model"))};

    SedBase::Impl::serialise(node);

    xmlNewProp(node, toConstXmlCharPtr("language"), toConstXmlCharPtr("urn:sedml:language:cellml"));
    xmlNewProp(node, toConstXmlCharPtr("source"), toConstXmlCharPtr(source(pBasePath, pOmexLocation)));

    xmlAddChild(pNode, node);

    // Add the changes, if any, to our SED-ML model.

    if (!mChanges.empty()) {
        auto *sedListOfChangeNodes {xmlNewNode(nullptr, toConstXmlCharPtr("listOfChanges"))};

        xmlAddChild(node, sedListOfChangeNodes);

        for (const auto &change : mChanges) {
            change->pimpl()->serialise(sedListOfChangeNodes);
        }
    }
}

void SedModel::Impl::keepTrackOfSedmlChanges()
{
    mSedmlChanges = mChanges;
}

void SedModel::Impl::updateSedmlModel(libsedml::SedModel *pSedmlModel, const std::string &pBasePath) const
{
    // Update the source of the given libSEDML model, but only if it doesn't refer to our file anymore (see
    // updatedUriReference()).

    pSedmlModel->setSource(updatedUriReference(pSedmlModel->getSource(), mFile->path(), pBasePath));

    // Update or remove the libSEDML changes from which our changes were populated, going backwards so that the index of
    // a libSEDML change remains valid.
    // Note: a libSEDML change from which we didn't populate a change (e.g. because it is not supported or not valid) is
    //       kept as is.

    std::unordered_map<const SedChange *, libsedml::SedBase *> sedmlChanges;

    for (auto i {pSedmlModel->getNumChanges()}; i-- > 0;) {
        const auto *sedmlChange {static_cast<const libsedml::SedModel *>(mSedmlObject)->getChange(i)};
        auto change {std::ranges::find_if(mSedmlChanges, [sedmlChange](const auto &pChange) {
            return pChange->pimpl()->mSedmlObject == sedmlChange;
        })};

        if (change == mSedmlChanges.end()) {
            continue;
        }

        if (std::ranges::find(mChanges, *change) != mChanges.end()) {
            auto *updatedSedmlChange {pSedmlModel->getChange(i)};

            (*change)->pimpl()->updateSedmlChange(updatedSedmlChange);

            sedmlChanges.emplace(change->get(), updatedSedmlChange);
        } else {
            delete pSedmlModel->removeChange(i);
        }
    }

    // Add our new changes and make sure that the libSEDML changes are in the same order as our changes since the order
    // in which some changes are applied may matter (e.g. if they are for the same variable).

    std::vector<libsedml::SedBase *> orderedSedmlChanges;

    for (const auto &change : mChanges) {
        auto sedmlChange {sedmlChanges.find(change.get())};

        if (sedmlChange != sedmlChanges.end()) {
            orderedSedmlChanges.push_back(sedmlChange->second);
        } else {
            change->pimpl()->addSedmlChange(pSedmlModel);

            orderedSedmlChanges.push_back(pSedmlModel->getChange(pSedmlModel->getNumChanges() - 1));
        }
    }

    reorderSedmlObjects(pSedmlModel->getListOfChanges(), orderedSedmlChanges);
}

SedModel::SedModel(const SedDocumentPtr &pDocument, const FilePtr &pFile)
    : SedBase(std::make_unique<Impl>(pDocument, pFile))
{
}

SedModel::~SedModel() = default;

SedModel::Impl *SedModel::pimpl()
{
    return static_cast<Impl *>(SedBase::pimpl());
}

const SedModel::Impl *SedModel::pimpl() const
{
    return static_cast<const Impl *>(SedBase::pimpl());
}

SedModelPtr SedModel::create(const SedDocumentPtr &pDocument, const FilePtr &pFile)
{
    return SedModelPtr {new SedModel {pDocument, pFile}};
}

const FilePtr &SedModel::file() const
{
    return pimpl()->file();
}

bool SedModel::hasChanges() const
{
    return pimpl()->hasChanges();
}

size_t SedModel::changeCount() const
{
    return pimpl()->changeCount();
}

const SedChangePtrs &SedModel::changes() const
{
    return pimpl()->changes();
}

const SedChangePtr &SedModel::change(size_t pIndex) const
{
    return pimpl()->change(pIndex);
}

bool SedModel::addChange(const SedChangePtr &pChange)
{
    return pimpl()->addChange(pChange);
}

bool SedModel::removeChange(const SedChangePtr &pChange)
{
    return pimpl()->removeChange(pChange);
}

bool SedModel::removeAllChanges()
{
    return pimpl()->removeAllChanges();
}

} // namespace libOpenCOR
