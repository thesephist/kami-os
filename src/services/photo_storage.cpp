#include "services/photo_storage.h"
#include "services/uploads.h"
#include "services/photo_upload_backlog.h"
#include "services/gallery_receipt.h"
#include "services/media_upload_index.h"
#include "hal/hal_sd.h"
#include "core/cine_exif.h"
#include "core/board_time.h"
#include <stdio.h>
#include <string.h>

namespace services { namespace photos {
bool initialize() {
    if (!hal::sd::ensureMediaMounted()) return false;
    (void)uploads::ensureInit();
    return hal::sd::ensureDir("/photos");
}
bool available() { return hal::sd::mounted(); }
Target prepare() {
    // The sequence lives in the queue manifest, which can fall behind the card (a
    // lost or restored manifest, a card from another device). Skip names already
    // taken, as video does, instead of failing the shot ("Could not create photo").
    for (unsigned attempt = 0; attempt < 16; ++attempt) {
        Target target;
        char queuePath[64] = {};
        target.sequence = uploads::queue().generatePath("IMG", ".jpg", queuePath, sizeof(queuePath));
        if (!target.sequence) return {};
        const char* slash = strrchr(queuePath, '/');
        const char* name = slash ? slash + 1 : queuePath;
        const int n = snprintf(target.path, sizeof(target.path), "/photos/%s", name);
        if (!name[0] || n < 0 || (size_t)n >= sizeof(target.path)) return {};
        if (!hal::sd::exists(target.path)) return target;
    }
    return {};
}
void markCaptured(Target& target) {
    target.capturedAtUnix = core::time::isSynced() ? static_cast<uint32_t>(::time(nullptr)) : 0;
}
bool write(const Target& target, const uint8_t* jpeg, size_t length) {
    return write(target, jpeg, length, nullptr, 0);
}
bool write(const Target& target, const uint8_t* jpeg, size_t length,
           const uint8_t* exif, size_t exifLength) {
    if (!target.valid() || !jpeg || !length) return false;
    hal::sd::FilePart parts[3] = {{jpeg, length}};
    if (exifLength) {
        const size_t offset = core::cine::exifInsertionOffset(jpeg, length);
        if (!offset || !exif || exifLength < 10 || exifLength > core::cine::exifCapacity ||
            exif[0] != 0xff || exif[1] != 0xe1 ||
            ((size_t(exif[2]) << 8) | exif[3]) != exifLength - 2 ||
            memcmp(exif + 4, "Exif\0\0", 6)) return false;
        parts[0].length = offset;
        parts[1] = {exif, exifLength};
        parts[2] = {jpeg + offset, length - offset};
    }
    return hal::sd::writePhotoFile(target.path, parts, exifLength ? 3 : 1, true);
}
static bool requestUpload(const Target& saved) {
    return uploads::queue().enqueue("image", saved.path, "image/jpeg", false, saved.capturedAtUnix);
}
bool enqueueCapture(const Target& saved) {
    if (!saved.valid()) return false;
    // enqueue already commits and verifies the media index, including overflow.
    // Retry the index separately only when admission failed.
    const bool accepted = requestUpload(saved);
    if (!accepted) {
        if (!hal::sd::exists(saved.path) || gallery_receipt::suppressed(saved.path)) return false;
        if (!media_upload_index::remember("image", saved.path, "image/jpeg", false, saved.capturedAtUnix))
            photo_upload_backlog::changed();
    }
    auto* queue = uploads::readyQueue();
    if (queue) photo_upload_backlog::saved(queue->counts());
    return accepted || queue != nullptr;
}
bool enqueue(const Target& saved) {
    if (!saved.valid()) return false;
    if (requestUpload(saved)) return true;
    // Saved originals remain pending on SD even when the scheduling window is full.
    return hal::sd::exists(saved.path) && uploads::readyQueue()!=nullptr &&
           !gallery_receipt::suppressed(saved.path);
}
} }
