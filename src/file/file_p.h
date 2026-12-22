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

#include "logger_p.h"

#include "cellmlfile.h"
#include "omexfile.h"
#include "sedmlfile.h"

#include "libopencor/file.h"

#include <filesystem>

namespace libOpenCOR {

class File::Impl: public Logger::Impl
{
public:
    Type mType {Type::UNKNOWN_FILE};

    std::filesystem::path mFilePath;
    std::string mFileName;
    std::string mUrl;
    std::string mVirtualFileName;

    bool mTypeChecked {false};
    bool mRetrieveContents {true};
    bool mContentsRetrieved {false};
    UnsignedChars mContents;
    size_t mContentsVersion {0};
    bool mDownloaded {false};

    CellmlFilePtr mCellmlFile;
    SedmlFilePtr mSedmlFile;
    OmexFilePtr mOmexFile;

    explicit Impl(const std::string &pFileNameOrUrl, bool pRetrieveContents);
    ~Impl() override;

    void checkType(const FilePtr &pOwner, bool pResetType = false);

    Type type() const;
    const std::string &fileName() const;
    const std::string &url() const;
    const std::string &path() const;

    const UnsignedChars &contents();
    void setContents(const UnsignedChars &pContents);

    Strings unresolvedReferences() const;

    const FilePtr &masterFile() const;

    bool hasChildFiles() const;
    size_t childFileCount() const;
    const Strings &childFileNames() const;
    const FilePtrs &childFiles() const;
    const FilePtr &childFile(size_t pIndex) const;
#ifdef __EMSCRIPTEN__
    const FilePtr &childFileFromFileName(const std::string &pFileName) const;
#else
    const FilePtr &childFile(const std::string &pFileName) const;
#endif

    FilePtr setChildFileContents(const std::string &pFileName, const UnsignedChars &pContents) const;

    UnsignedChars omexContents(const SedDocumentPtr &pDocument) const;
};

} // namespace libOpenCOR
