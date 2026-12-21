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

#include "libopencor/sedmodel.h"

namespace libsedml {
class SedModel;
} // namespace libsedml

namespace libOpenCOR {

class SedModel::Impl: public SedBase::Impl
{
public:
    std::string mBasePath;
    FilePtr mFile;

    SedChangePtrs mChanges;

    // Note: the changes with which we were populated from our SED-ML file, if any, so that we can tell which of them
    //       have been added or removed since then.

    SedChangePtrs mSedmlChanges;

    explicit Impl(const SedDocumentPtr &pDocument, const FilePtr &pFile);

    const FilePtr &file() const;

    bool isValid();

    bool hasChanges() const;
    size_t changeCount() const;
    const SedChangePtrs &changes() const;
    const SedChangePtr &change(size_t pIndex) const;
    bool addChange(const SedChangePtr &pChange);
    bool removeChange(const SedChangePtr &pChange);
    bool removeAllChanges();

    void setBasePath(const std::string &pBasePath);
    std::string source(const std::string &pBasePath) const;
    std::string source() const;
    void serialise(xmlNodePtr pNode) const override;

    void keepTrackOfSedmlChanges();

    bool isSourceOfFile(const std::string &pSource) const;

    void updateSedmlModel(libsedml::SedModel *pSedmlModel) const;
};

} // namespace libOpenCOR
