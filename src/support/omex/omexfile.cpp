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

#include "omexfile_p.h"
#include "file_p.h"
#include "seddocument_p.h"

#include "utils.h"

#include "combine/combinearchive.h"
#include "combine/knownformats.h"
#include "omex/CaContent.h"
#include "omex/CaOmexManifest.h"
#include "zipper/unzipper.h"
#include "zipper/zipper.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace libOpenCOR {

namespace {

constexpr auto MANIFEST_FILE_NAME {"manifest.xml"};

std::string archiveLocation(const FilePtr &pFile, std::string &pVirtualFileName)
{
    // Determine the location of the OMEX file, i.e. the location where its files are "virtually" extracted (e.g.
    // "/some/path/archive.omex.contents/").
    // Note #1: the files of an OMEX file are managed by the file manager using their file name, so each OMEX file must
    //          have its own location. This means that a remote OMEX file that has no local copy (i.e. it was not
    //          downloaded), and therefore no file name, must use a virtual file name that is unique to it.
    // Note #2: the virtual file name of an OMEX file is kept (in the given virtual file name), so that its location
    //          doesn't change when its contents are set again. Otherwise, the unresolved references of its files, which
    //          may be located within the OMEX file, would change every time and could never be resolved.
    // Note #3: we canonicalise the location since the files of the OMEX file have a canonical file name (see
    //          File::create()), which we need to be able to compare against (see OmexFile::Impl::file()). For instance,
    //          the temporary directory on macOS is a symbolic link (i.e. "/var/..." vs. "/private/var/...").

    static std::atomic<uint64_t> virtualFileNameCounter {0};

    auto fileName {pFile->fileName()};

    if (fileName.empty()) {
        if (pVirtualFileName.empty()) {
            std::error_code errorCode;

            pVirtualFileName = pathToString(std::filesystem::temp_directory_path(errorCode) / ("libOpenCOR_" + std::to_string(++virtualFileNameCounter) + ".virtual"));
        }

        fileName = pVirtualFileName;
    }

    return pathToString(stringToPath(canonicalFileName(fileName + ".contents") + "/"));
}

std::string fileFormat(const FilePtr &pFile, const std::string &pLocation)
{
    // Determine the format of the given file using its type or, if it is not recognised, the extension of its location
    // (e.g. "http://purl.org/NET/mediatypes/application/json" for "simulation.json"), defaulting to the format of a
    // binary file if the extension is not known.
    // Note: libCOMBINE's "omex" format is the format of an OMEX metadata file, not of an OMEX file, hence we specify
    //       the format of an OMEX file ourselves.

    switch (pFile->type()) {
    case File::Type::CELLML_FILE:
        return libcombine::KnownFormats::lookupFormat("cellml");
    case File::Type::SEDML_FILE:
        return libcombine::KnownFormats::lookupFormat("sedml");
    case File::Type::OMEX_FILE:
        return "http://identifiers.org/combine.specifications/omex";
    default:
        break;
    }

    auto extension {pathToString(stringToPath(decodeUrl(pLocation)).extension())};

    if (!extension.empty()) {
        extension.erase(0, 1);

        std::ranges::transform(extension, extension.begin(), [](unsigned char pChar) {
            return static_cast<char>(std::tolower(pChar));
        });
    }

    auto res {libcombine::KnownFormats::lookupFormat(extension)};

    return res.empty() ? libcombine::KnownFormats::lookupFormat("bin") : res;
}

std::string zipEntryFileName(const std::string &pName)
{
    // Determine the normalised file name of the ZIP entry with the given name, so that it can be compared with that of
    // another ZIP entry (e.g. "file.txt" for "file.txt", "./file.txt", and "/file.txt").
    // Note: the name of a ZIP entry is a file name, not a URI reference, so it must not be percent-decoded.

    return pathToString(stringToPath(pName).relative_path().lexically_normal());
}

bool isNormalisedFileLocation(const std::string &pLocation)
{
    // Determine whether the given location is that of a file, rather than of a directory (e.g. "folder/"), and is
    // normalised, i.e. whether it has no "." segment, ".." segment, or empty segment (e.g. "folder/../file.txt"),
    // except for a leading "./" or "/", which libCOMBINE removes when naming a ZIP entry.
    // Note #1: the location is a URI reference, so it must be percent-decoded (e.g. "folder/%2E%2E/file.txt").
    // Note #2: a location uses forward slashes while, on Windows, a file name uses backslashes, so we must convert the
    //          latter to compare them. This also means that a location with a backslash is not normalised on Windows.

    auto location {decodeUrl(pLocation)};

    if (location.starts_with("./")) {
        location.erase(0, 2);
    } else if (location.starts_with('/')) {
        location.erase(0, 1);
    }

    auto fileName {zipEntryFileName(location)};

#ifdef BUILDING_ON_WINDOWS
    fileName = forwardSlashPath(fileName);
#endif

    return !location.ends_with('/') && (location == fileName);
}

std::unique_ptr<zipper::Unzipper> createUnzipper(UnsignedChars &pContents)
{
    // Create an unzipper for the given contents, if they are those of a ZIP file.
    // Note: the contents of an OMEX file may not be those of a ZIP file since we only check that they start with the
    //       magic number of a ZIP file (see OmexFile::create()), in which case zipper throws an exception.

    try {
        return std::make_unique<zipper::Unzipper>(pContents);
    } catch (const std::exception &) {
        return {};
    }
}

std::unordered_set<std::string> zipEntryFileNames(zipper::Unzipper &pUnzipper)
{
    // Determine the normalised file name of all the entries of the given ZIP file.

    std::unordered_set<std::string> res;

    for (const auto &entry : pUnzipper.entries()) {
        res.insert(zipEntryFileName(entry.name));
    }

    return res;
}

bool extractZipEntry(zipper::Unzipper &pUnzipper, const zipper::ZipEntry &pEntry, UnsignedChars &pContents)
{
    // Extract the given ZIP entry.
    // Note #1: zipper either throws an exception or returns false if the entry cannot be extracted (e.g. because it
    //          uses a compression method that is not supported or because it is corrupted, respectively).
    // Note #2: zipper returns true if the compressed data of a corrupted entry ends too early, hence we also check the
    //          size of the extracted contents.

    try {
        return pUnzipper.extractEntryToMemory(pEntry.name, pContents) && (pContents.size() == pEntry.uncompressedSize);
    } catch (const std::exception &) {
        return false;
    }
}

void addZipEntry(zipper::Zipper &pZipper, const zipper::ZipEntry &pEntry, const UnsignedChars &pContents)
{
    // Add an entry with the given contents, and the name and timestamp of the given ZIP entry.

    std::istringstream stream {std::string(pContents.begin(), pContents.end())};
    std::tm timestamp {};

    timestamp.tm_sec = static_cast<int>(pEntry.unixdate.tm_sec);
    timestamp.tm_min = static_cast<int>(pEntry.unixdate.tm_min);
    timestamp.tm_hour = static_cast<int>(pEntry.unixdate.tm_hour);
    timestamp.tm_mday = static_cast<int>(pEntry.unixdate.tm_mday);
    timestamp.tm_mon = static_cast<int>(pEntry.unixdate.tm_mon);
    timestamp.tm_year = static_cast<int>(pEntry.unixdate.tm_year);

    pZipper.add(stream, timestamp, pEntry.name);
}

using ZipEntries = std::unordered_map<std::string, zipper::ZipEntry>;

ZipEntries zipEntries(zipper::Unzipper &pUnzipper)
{
    // Retrieve all the entries of the given ZIP file using their name as a key.

    ZipEntries res;

    for (const auto &entry : pUnzipper.entries()) {
        res.emplace(entry.name, entry);
    }

    return res;
}

ZipEntries::const_iterator listedZipEntry(const ZipEntries &pEntries, const std::string &pLocation)
{
    // Look for the ZIP entry for the given location, i.e. for a file that is listed in the manifest.
    // Note #1: a location is a URI reference while the name of a ZIP entry is a file name, so the entry for a
    //          percent-encoded location (e.g. "my%20file.cellml") should be named after its decoded location (e.g. "my
    //          file.cellml"). However, some tools name the entry after the location itself, so we first look for an
    //          entry named after the decoded location and, if there is none, for an entry named after the location
    //          itself. Similarly, a location may or may not start with "./" or "/" when the name of its entry doesn't
    //          or does.
    // Note #2: this is how libCOMBINE does it, which matters since it is libCOMBINE that writes an OMEX file.
    // Note #3: the manifest itself is not considered as being a file, even if it is listed in the manifest.

    std::string otherLocation;

    if (pLocation.starts_with("./")) {
        otherLocation = pLocation.substr(2);
    } else if (pLocation.starts_with('/')) {
        otherLocation = pLocation.substr(1);
    } else {
        otherLocation = "./" + pLocation;
    }

    for (const auto &name : {decodeUrl(pLocation), pLocation, decodeUrl(otherLocation), otherLocation}) {
        auto res {pEntries.find(name)};

        if ((res != pEntries.end()) && (name != MANIFEST_FILE_NAME)) {
            return res;
        }
    }

    return pEntries.end();
}

bool removeUnreadableEntries(UnsignedChars pOriginalContents, const Strings &pLocations,
                             libcombine::CaOmexManifest &pManifest)
{
    // Remove from the given manifest the entries that are not for one of our files, i.e. the entries that we ignored
    // when loading the given original OMEX file (see OmexFile::Impl::Impl()), and which file cannot be extracted.
    // Return whether one of those entries was flagged as the master file.
    // Note #1: libCOMBINE extracts the files of those entries when writing an OMEX file. If one of them cannot be
    //          extracted, then it either fails to write the OMEX file or writes a corrupted version of that file.
    // Note #2: see addUnlistedFiles() for why the original contents are passed by value.

    auto unzipper {createUnzipper(pOriginalContents)};
    auto entries {(unzipper != nullptr) ? zipEntries(*unzipper) : ZipEntries {}};
    auto res {false};

    for (auto i {pManifest.getNumContents()}; i-- > 0;) {
        const auto location {pManifest.getContent(i)->getLocation()};

        if (std::ranges::find(pLocations, location) != pLocations.end()) {
            continue;
        }

        const auto entry {listedZipEntry(entries, location)};
        UnsignedChars contents;

        if ((entry != entries.end()) && !extractZipEntry(*unzipper, entry->second, contents)) {
            const std::unique_ptr<libcombine::CaContent> content {pManifest.removeContent(i)};

            res = res || content->getMaster();
        }
    }

    return res;
}

void removeMissingFiles(UnsignedChars pOriginalContents, const std::unordered_set<std::string> &pSetFileNames,
                        UnsignedChars &pContents)
{
    // Remove from the given rebuilt OMEX file the empty files that libCOMBINE added for the entries of the manifest
    // which file is missing from the given original OMEX file (e.g. because it is a remote file), unless their contents
    // have been set, i.e. unless their normalised file name is one of the given ones.
    // Note #1: the entries themselves are kept in the manifest, so that we don't lose the reference to those files.
    // Note #2: a file cannot be removed from a ZIP file using zipper, so we create a new ZIP file with the other files.
    // Note #3: see addUnlistedFiles() for why the original contents are passed by value.

    auto originalUnzipper {createUnzipper(pOriginalContents)};
    auto originalFileNames {(originalUnzipper != nullptr) ? zipEntryFileNames(*originalUnzipper) : std::unordered_set<std::string> {}};
    zipper::Unzipper unzipper {pContents};
    auto entries {unzipper.entries()};
    auto missingFileCount {std::erase_if(entries, [&](const auto &pEntry) {
        const auto fileName {zipEntryFileName(pEntry.name)};

        return (pEntry.uncompressedSize == 0) && !originalFileNames.contains(fileName) && !pSetFileNames.contains(fileName);
    })};

    if (missingFileCount == 0) {
        return;
    }

    // Note: the new ZIP file gets created when the zipper is closed.

    UnsignedChars newContents;
    zipper::Zipper zipper {newContents};

    for (const auto &entry : entries) {
        UnsignedChars contents;

        extractZipEntry(unzipper, entry, contents);
        addZipEntry(zipper, entry, contents);
    }

    zipper.close();

    pContents = std::move(newContents);
}

void addUnlistedFiles(UnsignedChars pOriginalContents, UnsignedChars &pContents)
{
    // Add to the given rebuilt OMEX file the files of the given original OMEX file that it doesn't have, i.e. the files
    // that are not listed in the manifest since libCOMBINE only writes those that are.
    // Note #1: those files remain unlisted, i.e. we don't add them to the manifest.
    // Note #2: a file of the rebuilt OMEX file has precedence over an unlisted file with the same name since it was
    //          added using that name. This is also what prevents the original manifest from being added.
    // Note #3: a file that cannot be extracted cannot be added, so it is skipped.
    // Note #4: if the original OMEX file is not a ZIP file, then there is nothing to add.
    // Note #5: zipper needs a non-const buffer (even though it makes a copy of it and doesn't modify it), hence the
    //          original contents are passed by value.

    auto originalUnzipper {createUnzipper(pOriginalContents)};

    if (originalUnzipper == nullptr) {
        return;
    }

    zipper::Unzipper unzipper {pContents};
    auto fileNames {zipEntryFileNames(unzipper)};
    std::vector<zipper::ZipEntry> unlistedEntries;

    for (const auto &entry : originalUnzipper->entries()) {
        if (fileNames.insert(zipEntryFileName(entry.name)).second) {
            unlistedEntries.push_back(entry);
        }
    }

    if (unlistedEntries.empty()) {
        return;
    }

    // Note: the given rebuilt OMEX file gets updated when the zipper is closed, i.e. when it goes out of scope.

    zipper::Zipper zipper {pContents};

    for (const auto &entry : unlistedEntries) {
        UnsignedChars contents;

        if (extractZipEntry(*originalUnzipper, entry, contents)) {
            addZipEntry(zipper, entry, contents);
        }
    }
}

void flagUtf8FileNames(UnsignedChars &pContents)
{
    // Flag the non-ASCII file names of the given rebuilt OMEX file as being encoded in UTF-8, if they are, since zipper
    // doesn't do it and other tools would otherwise garble them, and therefore not find the files that are listed in
    // the manifest. To do so, we go through the headers of the central directory, each of which gives us the location
    // of the corresponding local file header, which also needs to be flagged (see
    // https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT).
    // Note #1: the rebuilt OMEX file was created by zipper, so it is valid and has no comment, which means that its end
    //          of central directory record is at its very end.
    // Note #2: the central directory is followed by a record that has another signature.

    static constexpr size_t END_OF_CENTRAL_DIRECTORY_RECORD_SIZE {22};
    static constexpr size_t CENTRAL_DIRECTORY_LOCATION_OFFSET {16};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_SIGNATURE {0x02014B50};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_SIZE {46};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET {8};
    static constexpr size_t FILE_NAME_SIZE_OFFSET {28};
    static constexpr size_t EXTRA_FIELD_SIZE_OFFSET {30};
    static constexpr size_t FILE_COMMENT_SIZE_OFFSET {32};
    static constexpr size_t LOCAL_FILE_HEADER_LOCATION_OFFSET {42};
    static constexpr size_t LOCAL_FILE_HEADER_FLAGS_OFFSET {6};
    static constexpr unsigned char UTF8_FLAG {0x08}; // Bit 11 of the flags, i.e. bit 3 of their second byte.

    auto number {[&pContents](size_t pOffset, size_t pByteCount) {
        // Note: the numbers in a ZIP file are little-endian.

        static constexpr size_t BITS_PER_BYTE {8};

        size_t res {0};

        for (size_t i {pByteCount}; i-- > 0;) {
            res = (res << BITS_PER_BYTE) | pContents[pOffset + i];
        }

        return res;
    }};
    auto header {number(pContents.size() - END_OF_CENTRAL_DIRECTORY_RECORD_SIZE + CENTRAL_DIRECTORY_LOCATION_OFFSET, 4)};

    while (number(header, 4) == CENTRAL_DIRECTORY_HEADER_SIGNATURE) {
        const auto fileNameSize {number(header + FILE_NAME_SIZE_OFFSET, 2)};
        const auto fileName {pContents.begin() + static_cast<std::ptrdiff_t>(header + CENTRAL_DIRECTORY_HEADER_SIZE)};

        if (isNonAsciiUtf8({fileName, fileName + static_cast<std::ptrdiff_t>(fileNameSize)})) {
            pContents[header + CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET + 1] |= UTF8_FLAG;
            pContents[number(header + LOCAL_FILE_HEADER_LOCATION_OFFSET, 4) + LOCAL_FILE_HEADER_FLAGS_OFFSET + 1] |= UTF8_FLAG;
        }

        header += CENTRAL_DIRECTORY_HEADER_SIZE + fileNameSize + number(header + EXTRA_FIELD_SIZE_OFFSET, 2)
                  + number(header + FILE_COMMENT_SIZE_OFFSET, 2);
    }
}

} // namespace

OmexFile::Impl::Impl(const FilePtr &pFile, libcombine::CombineArchive *pArchive, UnsignedChars &&pArchiveContents)
    : mArchiveContents(std::move(pArchiveContents))
    , mArchive(pArchive)
    , mArchiveLocation(archiveLocation(pFile, pFile->pimpl()->mVirtualFileName))
    , mArchiveLocationSize(mArchiveLocation.size())
{
    // Make sure that our manifest, if any, can be extracted.
    // Note: libCOMBINE may have used what it could extract from it, so we must not rely on the entries that it gives
    //       us.

    auto unzipper {createUnzipper(mArchiveContents)};
    auto entries {(unzipper != nullptr) ? zipEntries(*unzipper) : ZipEntries {}};
    auto manifestEntry {entries.find(MANIFEST_FILE_NAME)};
    UnsignedChars manifestContents;

    mHasUnreadableManifest = (manifestEntry != entries.end())
                             && !extractZipEntry(*unzipper, manifestEntry->second, manifestContents);

    if (mHasUnreadableManifest) {
        addWarning("The manifest of the OMEX file cannot be extracted. The files in the OMEX file have been ignored.");

        return;
    }

    // Extract all the files contained in the OMEX file.

    auto fileCount {static_cast<size_t>(mArchive->getNumEntries())};

    mFiles.reserve(fileCount);
    mFileNames.reserve(fileCount);

    std::unordered_map<std::string, size_t> fileIndexes;

    mOriginalFileFormats.reserve(fileCount);
    mOriginalFileContentsVersions.reserve(fileCount);

    for (int i {0}; i < mArchive->getNumEntries(); ++i) {
        const auto *entry {mArchive->getEntry(i)};
        auto location {entry->getLocation()};

        // Make sure that the file is located within the OMEX file (see fileInfo()).

        auto [isLocatedWithinArchive, fileNameOrUrl, fileName] {fileInfo(location)};

        if (!isLocatedWithinArchive) {
            std::string warning;

            warning.reserve(location.size() + 64); // NOLINT

            warning += "The file '";
            warning += location;
            warning += "' is not located within the OMEX file. It has been ignored.";

            addWarning(warning);

            continue;
        }

        // Skip a location that refers to the OMEX file itself.
        // Note: libCOMBINE skips the "." location, which is how an OMEX file normally refers to itself, but not the
        //       other locations that refer to it (e.g. "./" or "/"), which would otherwise result in a file for the
        //       directory in which we extract the OMEX file.

        if (fileName == mArchiveLocation) {
            continue;
        }

        // Make sure that the file is not the same as a file that we have already extracted.
        // Note: different locations may refer to the same file (e.g. "./my%20file.cellml" and "./my file.cellml", or
        //       "./file.cellml" and "file.cellml"). This is an ambiguity in the OMEX file itself, so we keep the first
        //       file and ignore the other ones (File::create() would otherwise return the same file, which contents
        //       would get replaced and which would be counted several times). We do, however, honour the master
        //       attribute of an ignored entry since it still refers to the file that we kept, and we keep track of its
        //       location so that it can still be used to retrieve that file (see file()).

        if (auto fileIndex {fileIndexes.find(fileName)}; fileIndex != fileIndexes.end()) {
            const auto &fileLocation {mFileNames[fileIndex->second]};
            std::string warning;

            warning.reserve(location.size() + fileLocation.size() + 64); // NOLINT

            warning += "The file '";
            warning += location;
            warning += "' is the same as the file '";
            warning += fileLocation;
            warning += "'. It has been ignored.";

            addWarning(warning);

            mIgnoredFileNameIndexes.emplace(location, fileIndex->second);

            if (entry->getMaster()) {
                mFlaggedMasterFile = mFiles[fileIndex->second];
            }

            continue;
        }

        fileIndexes.emplace(fileName, mFiles.size());

        // Retrieve the contents of the file.
        // Note #1: we don't rely on libCOMBINE to do this since it either throws an exception or returns some corrupted
        //          contents if the file cannot be extracted (e.g. because it uses a compression method that is not
        //          supported or because it is corrupted).
        // Note #2: a file that cannot be extracted is kept, but with no contents, rather than ignored, so that it is
        //          still taken into account when determining our master file (see masterFileInfo()).
        // Note #3: the same is true for a file that is missing from the OMEX file (e.g. because it is a remote file).
        //          This includes the manifest, if it lists itself (see listedZipEntry()), but this needs no warning.

        const auto zipEntry {listedZipEntry(entries, location)};
        UnsignedChars contents;

        if (zipEntry == entries.end()) {
            if (fileName != mArchiveLocation + MANIFEST_FILE_NAME) {
                std::string warning;

                warning.reserve(location.size() + 80); // NOLINT

                warning += "The file '";
                warning += location;
                warning += "' is missing from the OMEX file. Its contents have been left empty.";

                addWarning(warning);
            }
        } else if (!extractZipEntry(*unzipper, zipEntry->second, contents)) {
            std::string warning;

            warning.reserve(location.size() + 80); // NOLINT

            warning += "The file '";
            warning += location;
            warning += "' cannot be extracted from the OMEX file. Its contents have been left empty.";

            addWarning(warning);

            contents.clear();
        }

        // Note: we only set the contents of the file for now, i.e. we don't check its type yet (see below).

        auto file {File::create(fileNameOrUrl)};

        file->pimpl()->setContents(contents);

        mFiles.push_back(file);
        mFileNames.push_back(location);
        mOriginalFileFormats.push_back(entry->getFormat());

        if (entry->getMaster()) {
            mFlaggedMasterFile = file;
        }
    }

    // Determine the type of each file.
    // Note: we do this only once the contents of all the files have been set since a CellML file may import another
    //       CellML file from the OMEX file, and that file may come after it in the manifest.

    for (const auto &file : mFiles) {
        file->pimpl()->checkType(file, true);
    }

    // Keep track of the version of the contents of our original files.
    // Note: we do this only once the type of all the files has been determined since determining the type of a SED-ML
    //       file may result in the (same) contents of a CellML file being set again (see SedmlFile::Impl::Impl()).

    for (const auto &file : mFiles) {
        mOriginalFileContentsVersions.push_back(file->pimpl()->mContentsVersion);
    }

    // Keep track of our original master file.

    mOriginalMasterFile = masterFileInfo().masterFile;
}

OmexFile::Impl::~Impl()
{
    delete mArchive;
}

std::tuple<bool, std::string, std::string> OmexFile::Impl::fileInfo(const std::string &pLocation) const
{
    // Determine whether the file with the given location is located within the OMEX file, as well as its file name or
    // URL, and its file name.
    // Note #1: a location is a URI reference (see https://www.rfc-editor.org/rfc/rfc3986#section-4.1), so it may be
    //          percent-encoded (e.g. "my%20file.cellml"). Since mArchiveLocation is a local file name, we must decode
    //          the location to get the file name of the file.
    // Note #2: a location may have some ".." segments (e.g. "../file.cellml"), possibly percent-encoded (e.g.
    //          "%2E%2E/file.cellml"), in which case the file would be located outside of the OMEX file. It could then
    //          be confused with another managed file (which contents would get replaced) or even with the OMEX file
    //          itself (resulting in an infinite recursion), so such a file must be ignored. To determine where the file
    //          is located, we use its file name as determined by File::create().
    // Note #3: the file name of a file that is located within the OMEX file has no ".." component after the location of
    //          the OMEX file, unless it follows a symbolic link (see canonicalFileName()), in which case the file may
    //          be located outside of the OMEX file (e.g. "archive.omex.contents/../file.cellml" if
    //          "archive.omex.contents" is a symbolic link), so such a file must also be ignored.

    auto fileNameOrUrl {mArchiveLocation + decodeUrl(pLocation)};
    auto [isLocalFile, fileName] {retrieveFileInfo(fileNameOrUrl)};
    auto isLocatedWithinArchive {fileName.starts_with(mArchiveLocation)};

    if (isLocatedWithinArchive) {
        auto filePathWithinArchive {stringToPath(fileName.substr(mArchiveLocationSize))};

        isLocatedWithinArchive = std::ranges::none_of(filePathWithinArchive, [](const auto &pComponent) {
            return pComponent == "..";
        });
    }

    return {isLocatedWithinArchive, fileNameOrUrl, fileName};
}

OmexFile::Impl::MasterFileInfo OmexFile::Impl::masterFileInfo() const
{
    // Note: the contents of a file may be set without us knowing about it (see File::setContents()), so our master file
    //       must be determined every time it is needed. It is returned rather than kept track of, so that our OMEX file
    //       can be used from several threads at the same time.

    // Determine the number of CellML and SED-ML files that we have. The type of a file is determined using its contents
    // or, if they are not recognised (e.g. malformed XML), using its format, i.e. the one specified in the manifest or,
    // if the file was added since our OMEX file was loaded, the one that would be specified in the manifest. This means
    // that a broken SED-ML file is still considered to be a SED-ML file and, as such, cannot be silently ignored in
    // favour of a CellML file.

    MasterFileInfo res;
    FilePtr cellmlFile;
    FilePtr sedmlFile;

    for (size_t i {0}; i < mFiles.size(); ++i) {
        const auto &file {mFiles[i]};
        auto fileType {file->type()};

        if (fileType == File::Type::UNKNOWN_FILE) {
            const auto format {(i < mOriginalFileFormats.size()) ? mOriginalFileFormats[i] : fileFormat(file, mFileNames[i])};

            if (isCellmlFormat(format)) {
                fileType = File::Type::CELLML_FILE;
            } else if (isSedmlFormat(format)) {
                fileType = File::Type::SEDML_FILE;
            }
        }

        if (fileType == File::Type::CELLML_FILE) {
            if ((res.cellmlFileCount == 0) || (file == mOriginalMasterFile)) {
                cellmlFile = file;
            }

            ++res.cellmlFileCount;
        } else if (fileType == File::Type::SEDML_FILE) {
            if ((res.sedmlFileCount == 0) || (file == mOriginalMasterFile)) {
                sedmlFile = file;
            }

            ++res.sedmlFileCount;
        }
    }

    // Determine our master file, if none is flagged as such in the manifest.
    // Note #1: the master attribute is optional, so if no master file was specified then we consider the SED-ML file to
    //          be the master file, if there is only one SED-ML file, or the CellML file to be the master file, if there
    //          is no SED-ML file and only one CellML file. Otherwise, it is up to the user (or a tool like Web OpenCOR)
    //          to decide which file should be used.
    // Note #2: if there are several candidates because of some files that were added or modified since our OMEX file
    //          was loaded, then we keep our original master file, if it is one of those candidates.

    if (mFlaggedMasterFile != nullptr) {
        res.masterFile = mFlaggedMasterFile;

        return res;
    }

    const auto &candidateFile {(res.sedmlFileCount != 0) ? sedmlFile : cellmlFile};

    res.hasSeveralCandidates = ((res.sedmlFileCount != 0) ? res.sedmlFileCount : res.cellmlFileCount) > 1;
    res.masterFile = (!res.hasSeveralCandidates || (candidateFile == mOriginalMasterFile)) ? candidateFile : nullptr;

    return res;
}

std::string OmexFile::Impl::newSedmlFileName(const std::string &pCellmlFileName) const
{
    // Determine the location of a new SED-ML file for the CellML file with the given location, i.e. the location of the
    // CellML file with a ".sedml" extension rather than its own one (e.g. "model.sedml" for "model.cellml"), with, if
    // needed, a number so that it is the location of neither one of our files nor a file that is not listed in our
    // manifest (e.g. "model_1.sedml").
    // Note #1: the new SED-ML file must be in the same folder as the CellML file since the source of a model is
    //          serialised relative to the master file (see SedDocument::serialise()).
    // Note #2: we don't use std::filesystem::path::replace_extension() since a location is not a file name (e.g.
    //          pathToString() would use backslashes on Windows).

    auto baseName {pCellmlFileName};
    auto extensionPos {baseName.find_last_of("./")};

    if ((extensionPos != std::string::npos) && (baseName[extensionPos] == '.')) {
        baseName.erase(extensionPos);
    }

    auto archiveContents {mArchiveContents};
    auto unzipper {createUnzipper(archiveContents)};
    auto archiveFileNames {(unzipper != nullptr) ? zipEntryFileNames(*unzipper) : std::unordered_set<std::string> {}};

    for (size_t i {0};; ++i) {
        auto res {baseName + ((i == 0) ? "" : "_" + std::to_string(i)) + ".sedml"};
        auto fileName {std::get<2>(fileInfo(res))};

        if (!archiveFileNames.contains(zipEntryFileName(decodeUrl(res)))
            && std::ranges::none_of(mFiles, [&fileName](const auto &pFile) {
                   return pFile->fileName() == fileName;
               })) {
            return res;
        }
    }
}

size_t OmexFile::Impl::fileIndex(const std::string &pFileName) const
{
    // Return the index of the file with the given file name or, if there is no such file, the number of files that we
    // have.

    return static_cast<size_t>(std::ranges::find_if(mFiles, [&pFileName](const auto &pFile) {
                                   return pFile->fileName() == pFileName;
                               })
                               - mFiles.begin());
}

// NOLINTBEGIN(misc-no-recursion)
bool OmexFile::Impl::hasModifiedFiles() const
{
    // Return whether some files were added, or had their contents set, since our OMEX file was loaded, be it directly
    // or in an OMEX file that is one of our files.

    if (mFiles.size() > mOriginalFileContentsVersions.size()) {
        return true;
    }

    for (size_t i {0}; i < mFiles.size(); ++i) {
        const auto *fileImpl {mFiles[i]->pimpl()};

        if ((fileImpl->mContentsVersion != mOriginalFileContentsVersions[i])
            || ((fileImpl->mOmexFile != nullptr) && fileImpl->mOmexFile->pimpl()->hasModifiedFiles())) {
            return true;
        }
    }

    return false;
}

UnsignedChars OmexFile::Impl::contents(const SedDocumentPtr &pDocument) const
{
    // Make sure that the given document, if any, was created from our OMEX file, be it from us or from an OmexFile
    // object that we have replaced since then (see File::setContents()).

    if (pDocument != nullptr) {
        const auto &file {pDocument->pimpl()->mOmexFile};
        auto omexFile {(file != nullptr) ? file->pimpl()->mOmexFile : nullptr};

        if ((omexFile == nullptr) || (omexFile->pimpl() != this)) {
            return {};
        }
    }

    // Serialise the given document so that it can be written to the file from which it was created or, if that file is
    // a CellML file, to a new SED-ML file, which is to become our master file.
    // Note #1: the document is serialised using the location of the file from which it was created as its base path
    //          (see SedDocument::serialise()), so the source of a model in our OMEX file is relative to that file.
    // Note #2: the file from which the document was created was our master file at the time, but it may not be anymore
    //          (see masterFileInfo()).
    // Note #3: the contents of the file from which the document was created may have been set since then (e.g. to some
    //          contents that are temporarily invalid), so we must not rely on its current type to determine whether it
    //          was a CellML file. Instead, we rely on the document having no SED-ML file.
    // Note #4: our OMEX file may have been loaded after the document was created (see File::setContents()), so we look
    //          for the file from which the document was created using its file name. If we don't have it anymore or if
    //          the document was not created from a CellML file or a SED-ML file (i.e. we had no master file at the time
    //          or an unknown one), in which case that file name is empty, then the document cannot be written.
    // Note #5: if our OMEX file was loaded with the new SED-ML file to which the document was previously written, then
    //          we write the document to that file rather than to yet another new SED-ML file. A file with the same name
    //          that was added since our OMEX file was loaded is, however, not that file, so it must be kept as is.

    FilePtr documentFile;
    std::string newMasterFileName;
    UnsignedChars documentContents;

    if (pDocument != nullptr) {
        auto *documentImpl {pDocument->pimpl()};
        auto masterFileIndex {fileIndex(documentImpl->mMasterFileName)};

        if (masterFileIndex == mFiles.size()) {
            return {};
        }

        if (documentImpl->mSedmlFile != nullptr) {
            documentFile = mFiles[masterFileIndex];
        } else {
            const std::scoped_lock<std::mutex> lock {documentImpl->mNewSedmlFileNameMutex};
            auto newSedmlFileIndex {fileIndex(documentImpl->mNewSedmlFileName)};

            if (newSedmlFileIndex < mOriginalFileFormats.size()) {
                documentFile = mFiles[newSedmlFileIndex];
            } else {
                newMasterFileName = newSedmlFileName(mFileNames[masterFileIndex]);

                documentImpl->mNewSedmlFileName = std::get<2>(fileInfo(newMasterFileName));
            }
        }

        auto serialisation {pDocument->serialise()};

        documentContents = UnsignedChars(serialisation.begin(), serialisation.end());
    }

    // Determine the file, if any, that needs to be flagged as our master file in our manifest since it may otherwise
    // not be considered as such when our rebuilt OMEX file is loaded, i.e. the file to which the given document is
    // written, if any, or our master file, if there are several candidates (see masterFileInfo()).
    // Note: if our master file is already flagged as such in our manifest, then there is nothing to do.

    FilePtr masterFile;

    if (documentFile != nullptr) {
        if (documentFile != mFlaggedMasterFile) {
            masterFile = documentFile;
        }
    } else if (mFlaggedMasterFile == nullptr) {
        if (const auto info {masterFileInfo()}; info.hasSeveralCandidates) {
            masterFile = info.masterFile;
        }
    }

    // Rebuild our OMEX file from the entries and manifest of our original OMEX file, using the current contents of our
    // files (which may have been set since our OMEX file was loaded) or, for the file from which the given document, if
    // any, was created, the serialisation of that document.
    // Note #1: we use our own libCOMBINE archive rather than mArchive since mArchive processes the OMEX metadata of our
    //          original OMEX file (i.e. it removes the entries with some OMEX metadata from its manifest), which means
    //          that those entries would otherwise get replaced with some regenerated OMEX metadata.
    // Note #2: libCOMBINE retains pointers into the supplied buffer, which is fine since mArchiveContents outlives our
    //          libCOMBINE archive.
    // Note #3: we give libCOMBINE the location of a file as is (see Impl()). libCOMBINE then keeps the name of its
    //          entry in our original OMEX file, so only its contents change, while a file that was added since our OMEX
    //          file was loaded gets a new entry, which is named after its percent-decoded location.
    // Note #4: a file that was added since our OMEX file was loaded may have the same percent-decoded location as a
    //          file of our original OMEX file that is not listed in our manifest (e.g. "my%20file.txt" and "my
    //          file.txt"), in which case libCOMBINE would use the contents of the latter. So, we also set the contents
    //          of its entry, which results in libCOMBINE replacing the contents of the latter.
    // Note #5: a file may itself be an OMEX file, in which case its contents don't account for the changes made to its
    //          own files. So, if there are such changes, we use its rebuilt contents. Otherwise, we use its contents as
    //          is, so that it doesn't get needlessly modified.
    // Note #6: a file that was added since our OMEX file was loaded may already be listed in our manifest, i.e. if it
    //          contains some OMEX metadata (see note #1). So, we use the location of its existing entry, which may be
    //          different from the one that we were given (e.g. "./metadata.rdf" and "metadata.rdf"), rather than add a
    //          second entry for it.

    Strings locations {mFileNames};
    std::string masterFileName;
    libcombine::CombineArchive archive;

    if (!mHasUnreadableManifest) {
        archive.initializeFromBuffer(mArchiveContents, true);
    }

    std::unordered_set<std::string> setFileNames;
    std::unordered_map<std::string, std::string> manifestLocations;

    if (mFiles.size() > mOriginalFileFormats.size()) {
        for (int i {0}; i < archive.getNumEntries(); ++i) {
            const auto location {archive.getEntry(i)->getLocation()};

            manifestLocations.emplace(std::get<2>(fileInfo(location)), location);
        }
    }

    for (size_t i {0}; i < mFiles.size(); ++i) {
        const auto &file {mFiles[i]};
        auto &location {locations[i]};
        const auto &omexFile {file->pimpl()->mOmexFile};
        UnsignedChars rebuiltContents;

        if ((omexFile != nullptr) && omexFile->pimpl()->hasModifiedFiles()) {
            rebuiltContents = omexFile->pimpl()->contents({});
        }

        const auto &currentContents {rebuiltContents.empty() ? file->contents() : rebuiltContents};
        const auto &fileContents {(file == documentFile) ? documentContents : currentContents};

        if (i >= mOriginalFileFormats.size()) {
            const auto manifestLocation {manifestLocations.find(file->fileName())};

            if (manifestLocation != manifestLocations.end()) {
                location = manifestLocation->second;
            } else {
                archive.addFileFromBuffer(fileContents, location, fileFormat(file, location));
            }
        }

        archive.setEntryContents(location, fileContents);

        if ((i >= mOriginalFileContentsVersions.size())
            || (file->pimpl()->mContentsVersion != mOriginalFileContentsVersions[i])) {
            setFileNames.insert(zipEntryFileName(decodeUrl(location)));
        }

        if (file == masterFile) {
            masterFileName = location;
        }
    }

    // Return the contents of our original OMEX file if we have no manifest, i.e. if our original OMEX file has no
    // manifest (e.g. because it is not a ZIP file), or one that cannot be extracted, and no file was added to it
    // (libCOMBINE would otherwise have created a manifest), since there is then nothing to rebuild.

    auto *manifest {archive.getManifest()};

    if (manifest == nullptr) {
        return mArchiveContents;
    }

    // Remove the entries that we ignored and which file cannot be extracted. If one of them was how our master file was
    // flagged as such (i.e. it refers to the same file), then our master file needs to be flagged as such itself.

    const auto &flaggedMasterFile {(documentFile != nullptr) ? documentFile : mFlaggedMasterFile};

    if (removeUnreadableEntries(mArchiveContents, locations, *manifest) && (flaggedMasterFile != nullptr)) {
        masterFileName = locations[static_cast<size_t>(std::ranges::find(mFiles, flaggedMasterFile) - mFiles.begin())];
    }

    // Flag our master file as such in our manifest, if needed, or add our new master file, if any, after having made
    // sure that no other file is flagged as such in our manifest.

    for (unsigned int i {0}; i < manifest->getNumContents(); ++i) {
        auto *content {manifest->getContent(i)};

        if (newMasterFileName.empty() && (content->getLocation() == masterFileName)) {
            content->setMaster(true);
        } else if (!newMasterFileName.empty() || !masterFileName.empty()) {
            content->unsetMaster();
        }
    }

    if (!newMasterFileName.empty()) {
        archive.addFileFromBuffer(documentContents, newMasterFileName, libcombine::KnownFormats::lookupFormat("sedml"), true);
    }

    UnsignedChars res;

    archive.writeToBuffer(res);

    // Remove the empty files that were added for the files that are missing from our original OMEX file.

    removeMissingFiles(mArchiveContents, setFileNames, res);

    // Add the files of our original OMEX file that are not listed in our manifest.

    addUnlistedFiles(mArchiveContents, res);

    // Flag the non-ASCII file names as being encoded in UTF-8, if they are.

    flagUtf8FileNames(res);

    return res;
}
// NOLINTEND(misc-no-recursion)

FilePtr OmexFile::Impl::masterFile() const
{
    return masterFileInfo().masterFile;
}

size_t OmexFile::Impl::cellmlFileCount() const
{
    return masterFileInfo().cellmlFileCount;
}

size_t OmexFile::Impl::sedmlFileCount() const
{
    return masterFileInfo().sedmlFileCount;
}

bool OmexFile::Impl::hasFiles() const
{
    return !mFiles.empty();
}

size_t OmexFile::Impl::fileCount() const
{
    return mFiles.size();
}

const Strings &OmexFile::Impl::fileNames() const
{
    return mFileNames;
}

const FilePtrs &OmexFile::Impl::files() const
{
    return mFiles;
}

const FilePtr &OmexFile::Impl::file(size_t pIndex) const
{
    static const FilePtr NO_FILE_PTR;

    if (pIndex >= mFiles.size()) {
        return NO_FILE_PTR;
    }

    return mFiles[pIndex];
}

const FilePtr &OmexFile::Impl::file(const std::string &pFileName) const
{
    static const FilePtr NO_FILE_PTR;

    // Look for the file using its location, as returned by fileNames() (e.g. "./my%20file.cellml"), the location of an
    // entry that was ignored because it refers to the same file (e.g. "my%20file.cellml"), or its file name relative to
    // the OMEX file (e.g. "my file.cellml").
    // Note: a file name is never decoded (see retrieveFileInfo()), so we must look for the location of an ignored entry
    //       explicitly since it may be percent-encoded.

    for (size_t i {0}; i < mFileNames.size(); ++i) {
        if (mFileNames[i] == pFileName) {
            return mFiles[i];
        }
    }

    auto ignoredFileNameIndex {mIgnoredFileNameIndexes.find(pFileName)};

    if (ignoredFileNameIndex != mIgnoredFileNameIndexes.end()) {
        return mFiles[ignoredFileNameIndex->second];
    }

    auto [isLocalFile, fileName] {retrieveFileInfo(mArchiveLocation + pFileName)};

    for (const auto &file : mFiles) {
        if (file->fileName() == fileName) {
            return file;
        }
    }

    return NO_FILE_PTR;
}

FilePtr OmexFile::Impl::setFileContents(const std::string &pFileName, const UnsignedChars &pContents)
{
    // Make sure that the file with the given location would be located within the OMEX file, and that it would be
    // neither the OMEX file itself nor its manifest (which libCOMBINE generates when writing an OMEX file).

    auto [isLocatedWithinArchive, fileNameOrUrl, fileName] {fileInfo(pFileName)};

    if (!isLocatedWithinArchive || (fileName == mArchiveLocation) || (fileName == mArchiveLocation + MANIFEST_FILE_NAME)) {
        return {};
    }

    // Set the contents of the file, after having added it to our files if it is not one of them.
    // Note: different locations may refer to the same file (e.g. "./my%20file.cellml" and "./my file.cellml"), so we
    //       look for the file using its file name rather than its location.

    FilePtr res;

    for (const auto &file : mFiles) {
        if (file->fileName() == fileName) {
            res = file;

            break;
        }
    }

    if (res == nullptr) {
        // Make sure that the location is that of a file and that it is normalised since it is used to name the entry of
        // the file when rebuilding our OMEX file. Otherwise, the file might be lost when that OMEX file is extracted
        // using another tool.
        // Note: this doesn't matter for a file that we already have since we don't use the given location for it.

        if (!isNormalisedFileLocation(pFileName)) {
            return res;
        }

        res = File::create(fileNameOrUrl);

        mFiles.push_back(res);
        mFileNames.push_back(pFileName);
    }

    res->setContents(pContents);

    // Have our CellML files that (directly or indirectly) import the file resolve their imports again.
    // Note #1: the imports of a CellML file are resolved when determining its type, using the contents of the files
    //          that it imports, hence it would otherwise keep using the previous contents of the file.
    // Note #2: the order in which we do this doesn't matter since a CellML file uses the contents of all the files that
    //          it imports rather than their resolved version.

    for (const auto &file : mFiles) {
        auto *fileImpl {file->pimpl()};

        if ((fileImpl->mCellmlFile != nullptr) && fileImpl->mCellmlFile->imports(res)) {
            fileImpl->checkType(file, true);
        }
    }

    return res;
}

OmexFile::OmexFile(const FilePtr &pFile, libcombine::CombineArchive *pArchive, UnsignedChars &&pArchiveContents)
    : Logger(std::make_unique<Impl>(pFile, pArchive, std::move(pArchiveContents)))
{
#ifdef CODE_COVERAGE_ENABLED
    (void)pimpl();
#endif
}

OmexFile::~OmexFile() = default;

OmexFile::Impl *OmexFile::pimpl()
{
    return static_cast<Impl *>(Logger::mPimpl.get());
}

const OmexFile::Impl *OmexFile::pimpl() const
{
    return static_cast<const Impl *>(Logger::mPimpl.get());
}

OmexFilePtr OmexFile::create(const FilePtr &pFile)
{
    static const OmexFilePtr NO_OMEX_FILE_PTR;

    // Check whether the file is an OMEX file and if so then return its OmexFile object.

    if (pFile->pimpl()->type() == File::Type::OMEX_FILE) {
        return pFile->pimpl()->mOmexFile;
    }

    // Check whether the type of the file is already known and if so then return since there is no need to parse the
    // file contents again.

    if (pFile->pimpl()->mTypeChecked) {
        return NO_OMEX_FILE_PTR;
    }

    // Try to retrieve an OMEX file.
    // Note: an OMEX file is a ZIP file, so we make sure that it starts with 0x04034b50, which is the magic number used
    //       by a ZIP file (we ignore empty and spanned ZIP files). Indeed, libCOMBINE may crash depending on the file
    //       contents that is given to it.

    static const auto LS8 {8U};
    static const auto LS16 {16U};
    static const auto LS24 {24U};
    static const auto ZIP_MAGIC_NUMBER {0x04034b50};

    auto fileContents {pFile->contents()};

    if ((fileContents.size() > 4)
        && (fileContents[0] + (fileContents[1] << LS8) + (fileContents[2] << LS16) + (fileContents[3] << LS24) == ZIP_MAGIC_NUMBER)) {
        auto *archive {new libcombine::CombineArchive {}};

        try {
            archive->initializeFromBuffer(fileContents);
        } catch (const std::exception &) { // NOLINT(bugprone-empty-catch)
            // The manifest or some OMEX metadata cannot be extracted. In the former case, we have no entries while, in
            // the latter case, we have some entries, including one for those OMEX metadata. Either way, this is dealt
            // with when creating our OmexFile object.
        }

        // Note: libCOMBINE retains pointers into the supplied buffer, so we must not destroy it until the archive is
        //       gone hence we keep the original ZIP buffer alive for the lifetime of the archive by moving it into the
        //       OmexFile::Impl object.

        return OmexFilePtr {new OmexFile {pFile, archive, std::move(fileContents)}};
    }

    return NO_OMEX_FILE_PTR;
}

UnsignedChars OmexFile::contents(const SedDocumentPtr &pDocument) const
{
    return pimpl()->contents(pDocument);
}

const std::string &OmexFile::location() const
{
    return pimpl()->mArchiveLocation;
}

FilePtr OmexFile::masterFile() const
{
    return pimpl()->masterFile();
}

size_t OmexFile::cellmlFileCount() const
{
    return pimpl()->cellmlFileCount();
}

size_t OmexFile::sedmlFileCount() const
{
    return pimpl()->sedmlFileCount();
}

bool OmexFile::hasFiles() const
{
    return pimpl()->hasFiles();
}

size_t OmexFile::fileCount() const
{
    return pimpl()->fileCount();
}

const Strings &OmexFile::fileNames() const
{
    return pimpl()->fileNames();
}

const FilePtrs &OmexFile::files() const
{
    return pimpl()->files();
}

const FilePtr &OmexFile::file(size_t pIndex) const
{
    return pimpl()->file(pIndex);
}

const FilePtr &OmexFile::file(const std::string &pFileName) const
{
    return pimpl()->file(pFileName);
}

FilePtr OmexFile::setFileContents(const std::string &pFileName, const UnsignedChars &pContents)
{
    return pimpl()->setFileContents(pFileName, pContents);
}

} // namespace libOpenCOR
