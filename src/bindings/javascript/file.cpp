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

#include "stringconverter.h"

#include <libopencor>

namespace {

emscripten::val toUint8Array(const libOpenCOR::UnsignedChars &pContents)
{
    auto size {pContents.size()};

    if (size == 0) {
        return emscripten::val::global("Uint8Array").new_(0);
    }

    // Note: we avoid using emscripten::typed_memory_view() as an intermediate step since it creates a JavaScript's
    //       TypedArray view directly backed by wasmMemory.buffer. This is fragile since our memory can grow (see
    //       src/CMakeLists.txt). By performing the copy entirely within a single EM_ASM() block, HEAPU8 is fetched and
    //       used atomically.

    // clang-format off
    return emscripten::val::take_ownership(static_cast<emscripten::EM_VAL>(EM_ASM_PTR({
        let jsArray = new Uint8Array(HEAPU8.subarray($0, $0 + $1));

        return Emval.toHandle(jsArray);
    }, pContents.data(), size))); // clang-format on
}

libOpenCOR::UnsignedChars fromUint8Array(const emscripten::val &pContents)
{
    if (pContents.isNull() || pContents.isUndefined()) {
        return {};
    }

    // Note: avoid using emscripten::vecFromJSArray() since it internally uses typed_memory_view (see the note in
    //       toUint8Array() above).

    auto length {pContents["length"].as<size_t>()};
    libOpenCOR::UnsignedChars res(length);

    if (length > 0) {
        // clang-format off
        EM_ASM({
            HEAPU8.set(Emval.toValue($0).subarray(0, $2), $1);
        }, pContents.as_handle(), res.data(), length); // clang-format on
    }

    return res;
}

} // namespace

void fileApi()
{
    // File API.

    emscripten::enum_<libOpenCOR::File::Type>("File.Type")
        .value("UNKNOWN_FILE", libOpenCOR::File::Type::UNKNOWN_FILE)
        .value("CELLML_FILE", libOpenCOR::File::Type::CELLML_FILE)
        .value("SEDML_FILE", libOpenCOR::File::Type::SEDML_FILE)
        .value("OMEX_FILE", libOpenCOR::File::Type::OMEX_FILE);

    emscripten::class_<libOpenCOR::File, emscripten::base<libOpenCOR::Logger>>("File")
        // clang-format off
        .smart_ptr_constructor("File", emscripten::optional_override([](const JsString &pFileNameOrUrl) {
            return libOpenCOR::File::create(fromJsString(pFileNameOrUrl));
        }))
        .property("type", &libOpenCOR::File::type)
        .property("fileName", &JsStringResult<&libOpenCOR::File::fileName>::call)
        .property("url", &JsStringResult<&libOpenCOR::File::url>::call)
        .property("path", &JsStringResult<&libOpenCOR::File::path>::call)
        .function("contents", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis) {
            return toUint8Array(pThis->contents());
        }))
        .function("setContents", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis, const emscripten::val &pContents) {
            pThis->setContents(fromUint8Array(pContents));
        })) // clang-format on
        .property("unresolvedReferences", &libOpenCOR::File::unresolvedReferences)
        .property("masterFile", &libOpenCOR::File::masterFile)
        .property("hasChildFiles", &libOpenCOR::File::hasChildFiles)
        .property("childFileCount", &libOpenCOR::File::childFileCount)
        .property("childFileNames", &libOpenCOR::File::childFileNames)
        .property("childFiles", &libOpenCOR::File::childFiles)
        .function("childFile", &libOpenCOR::File::childFile)
        // clang-format off
        .function("childFileFromFileName", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis, const JsString &pFileName) {
            return pThis->childFileFromFileName(fromJsString(pFileName));
        }))
        .function("setChildFileContents", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis, const JsString &pFileName, const emscripten::val &pContents) {
            return pThis->setChildFileContents(fromJsString(pFileName), fromUint8Array(pContents));
        }))
        .function("omexContents", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis) {
            return toUint8Array(pThis->omexContents());
        }))
        .function("omexContents", emscripten::optional_override([](const libOpenCOR::FilePtr &pThis, const libOpenCOR::SedDocumentPtr &pDocument) {
            return toUint8Array(pThis->omexContents(pDocument));
        })); // clang-format on

    // clang-format off
    EM_ASM({
        if (Module["File"]) {
            Module["File"]["Type"] = Module["File.Type"];

            delete Module["File.Type"];
        }
    }); // clang-format on

    // FileManager API.
    // Note #1: our file manager is a static object, so it must never be deleted. However, any JavaScript object can be
    //          deleted (using its delete() method), in which case Embind deletes the C++ object to which it refers,
    //          even if it was returned by reference. So, we return a smart pointer that doesn't own our file manager,
    //          which means that only that smart pointer gets deleted.
    // Note #2: a smart pointer may be null, hence we use emscripten::nonnull to let TypeScript know that ours never is.

    emscripten::class_<libOpenCOR::FileManager>("FileManager")
        .smart_ptr<std::shared_ptr<libOpenCOR::FileManager>>("FileManager")
        // clang-format off
        .class_function("instance", emscripten::optional_override([]() {
            return std::shared_ptr<libOpenCOR::FileManager> {&libOpenCOR::FileManager::instance(), [](libOpenCOR::FileManager *) {}};
        }), emscripten::nonnull<emscripten::ret_val>()) // clang-format on
        .function("manage", &libOpenCOR::FileManager::manage)
        .function("unmanage", &libOpenCOR::FileManager::unmanage)
        .function("reset", &libOpenCOR::FileManager::reset)
        .property("hasFiles", &libOpenCOR::FileManager::hasFiles)
        .property("fileCount", &libOpenCOR::FileManager::fileCount)
        .property("files", &libOpenCOR::FileManager::files)
        .function("file", &libOpenCOR::FileManager::file)
        // clang-format off
        .function("fileFromFileNameOrUrl", emscripten::optional_override([](const libOpenCOR::FileManager &pThis, const JsString &pFileNameOrUrl) {
            return pThis.fileFromFileNameOrUrl(fromJsString(pFileNameOrUrl));
        })); // clang-format on
}
