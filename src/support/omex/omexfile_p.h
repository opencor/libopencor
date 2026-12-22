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

#include "omexfile.h"

#include <tuple>
#include <unordered_map>

namespace libOpenCOR {

class OmexFile::Impl: public Logger::Impl
{
public:
    UnsignedChars mArchiveContents;
    libcombine::CombineArchive *mArchive;
    std::string mArchiveLocation;
    size_t mArchiveLocationSize;
    std::vector<FilePtr> mFiles;
    std::vector<std::string> mFileNames;
    std::unordered_map<std::string, size_t> mIgnoredFileNameIndexes;
    bool mHasUnreadableManifest {false};

    // Note: the format, as specified in the manifest, and the version of the contents of the files with which our OMEX
    //       file was loaded, and the master file that it had then, if any. The files that were added since then come
    //       after those original files.

    Strings mOriginalFileFormats;
    std::vector<size_t> mOriginalFileContentsVersions;
    FilePtr mOriginalMasterFile;
    bool mHasFlaggedMasterFile {false};

    // Note: the contents of a file may be set without us knowing about it (see File::setContents()), so what follows
    //       must only be used after having called updateMasterFile(), hence it is mutable.

    mutable FilePtr mMasterFile;
    mutable bool mHasSeveralMasterFileCandidates {false};
    mutable size_t mCellmlFileCount {0};
    mutable size_t mSedmlFileCount {0};

    explicit Impl(const FilePtr &pFile, libcombine::CombineArchive *pArchive, UnsignedChars &&pArchiveContents);
    ~Impl() override;

    std::tuple<bool, std::string, std::string> fileInfo(const std::string &pLocation) const;
    void updateMasterFile() const;
    std::string newSedmlFileName(const std::string &pCellmlFileName) const;

    bool hasModifiedFiles() const;
    UnsignedChars contents(const SedDocumentPtr &pDocument) const;

    const FilePtr &masterFile() const;

    size_t cellmlFileCount() const;
    size_t sedmlFileCount() const;

    bool hasFiles() const;
    size_t fileCount() const;
    const Strings &fileNames() const;
    const FilePtrs &files() const;
    const FilePtr &file(size_t pIndex) const;
    const FilePtr &file(const std::string &pFileName) const;

    FilePtr setFileContents(const std::string &pFileName, const UnsignedChars &pContents);
};

} // namespace libOpenCOR
