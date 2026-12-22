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

void SedModel::Impl::setBasePath(const std::string &pBasePath)
{
    mBasePath = pBasePath;
}

std::string SedModel::Impl::source(const std::string &pBasePath) const
{
    auto res {pBasePath.empty() ?
                  urlPath(mFile->path()) :
#ifdef BUILDING_ON_WINDOWS
                  forwardSlashPath(relativePath(mFile->path(), pBasePath))};
#else
                  relativePath(mFile->path(), pBasePath)};
#endif

    // A model source is a URI reference, which gets decoded when it is for a local file and which query and fragment
    // are then ignored (see retrieveFileInfo() and SedmlFile::Impl::populateDocument()). So, for a local file, we must
    // percent-encode the percent signs, question marks, and number signs in its file name (e.g. "my%20model#1.cellml"
    // must become "my%2520model%231.cellml"), so that the model source can be decoded back to the file name of the
    // model.

    if (mFile->url().empty()) {
        std::string encodedSource;

        encodedSource.reserve(res.size());

        for (const auto sourceChar : res) {
            if (sourceChar == '%') {
                encodedSource += "%25";
            } else if (sourceChar == '?') {
                encodedSource += "%3F";
            } else if (sourceChar == '#') {
                encodedSource += "%23";
            } else {
                encodedSource += sourceChar;
            }
        }

        res = std::move(encodedSource);
    }

    // A relative model source which first segment contains a colon (e.g. "my:model.cellml") would be mistaken for a URI
    // with a scheme (i.e. "my"), so we prefix it with "./" (i.e. "./my:model.cellml"), as recommended by
    // https://www.rfc-editor.org/rfc/rfc3986#section-4.2.
    // Note: a model source is relative if we were given a base path (see relativePath()) or if the file name of a local
    //       model is relative (see urlPath()). An absolute file name, including one with the drive letter of a Windows
    //       file name (e.g. "C:/some/path/model.cellml"), becomes a "file" URL, which must not be prefixed.

    if ((!pBasePath.empty() || (mFile->url().empty() && !stringToPath(mFile->path()).is_absolute()))
        && (res.find(':') < res.find('/'))) {
        res.insert(0, "./");
    }

    // The file name or URL of the model may not be valid UTF-8 (e.g. "file:///some/path/%FF.cellml" gets
    // percent-decoded to "/some/path/\xFF.cellml") or may contain characters that are not allowed in an XML document
    // (e.g. "/some/path/\x01.cellml"), but the model source must be valid since it is an XML attribute. So, we
    // percent-encode those bytes (e.g. "\xFF.cellml" becomes "%FF.cellml"), which get decoded back when the SED-ML file
    // is loaded.
    // Note #1: this must be done after percent-encoding the percent signs of a local file name, so that the percent
    //          signs that we add here don't get percent-encoded.
    // Note #2: a null character is also percent-encoded (i.e. "%00"), so that the model source doesn't get truncated
    //          (and refer to another file). It doesn't, however, get decoded back (see decodeUrl()), so the model
    //          source won't refer to the model when the SED-ML file is loaded, but such a model cannot exist on disk
    //          anyway.

    return percentEncodeNonXmlCharacters(res);
}

std::string SedModel::Impl::source() const
{
    // Return our model source relative to our base path, if we have one and if that model source refers to our file
    // when resolved against our base path, or our absolute model source otherwise (e.g. if our file is remote and our
    // base path is local, or if they don't have the same scheme or host).

    if (!mBasePath.empty()) {
        auto res {source(mBasePath)};

        if (isSourceOfFile(res)) {
            return res;
        }
    }

    return source({});
}

void SedModel::Impl::serialise(xmlNodePtr pNode) const
{
    auto *node {xmlNewNode(nullptr, toConstXmlCharPtr("model"))};

    SedBase::Impl::serialise(node);

    xmlNewProp(node, toConstXmlCharPtr("language"), toConstXmlCharPtr("urn:sedml:language:cellml"));
    xmlNewProp(node, toConstXmlCharPtr("source"), toConstXmlCharPtr(source()));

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

bool SedModel::Impl::isSourceOfFile(const std::string &pSource) const
{
    // Determine whether the given model source refers to our file when resolved against our base path, in the same way
    // that it is resolved against the location of a SED-ML file when that file is loaded (see
    // SedmlFile::Impl::populateDocument() and FileManager::file()).
    // Note #1: our base path may be a URL, in which case we must not use std::filesystem::path since its separators are
    //          platform specific (see fileLocation()).
    // Note #2: making sure that our base path ends with a separator (by appending an empty path to it, if it is a local
    //          path) ensures that its location is our base path itself rather than its parent.
    // Note #3: the given model source can always be resolved since a model source with an unsupported scheme is ignored
    //          when a SED-ML file is loaded, i.e. no model gets populated from it. Still, we fall back to the given
    //          model source itself, which cannot refer to our file.

    auto isLocalBasePath {std::get<0>(retrieveFileInfo(mBasePath, false))};
    auto location {isLocalBasePath ?
                       fileLocation(true, pathToString(stringToPath(mBasePath) / "")) :
                       fileLocation(false, mBasePath.ends_with('/') ? mBasePath : mBasePath + "/")};
    auto resolvedSource {resolveUriReference(location, pSource)};
    auto [isLocalFile, fileNameOrUrl] {retrieveFileInfo(resolvedSource.value_or(pSource))};

    return isLocalFile ? mFile->url().empty() && (mFile->fileName() == fileNameOrUrl) : mFile->url() == fileNameOrUrl;
}

void SedModel::Impl::updateSedmlModel(libsedml::SedModel *pSedmlModel) const
{
    // Update the source of the given libSEDML model, but only if it doesn't refer to our file anymore (e.g. because we
    // are serialised against another base path), so that it is otherwise kept as is.
    // Note: a source that is empty or that only consists of a fragment (e.g. "#model", i.e. a model that is derived from
    //       another model) refers to the SED-ML file itself (see
    //       https://www.rfc-editor.org/rfc/rfc3986#section-4.4), whatever our base path, so it must always be kept as
    //       is.

    const auto &sedmlSource {pSedmlModel->getSource()};

    if (!sedmlSource.empty() && !sedmlSource.starts_with('#') && !isSourceOfFile(sedmlSource)) {
        pSedmlModel->setSource(source());
    }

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
