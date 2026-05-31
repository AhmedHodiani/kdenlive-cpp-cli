#include "utils.h"

#include "bin/projectclip.h"

namespace cli {
namespace clips {

const char* CLIP_ID_LIFECYCLE = R"(
ID Lifecycle:
  - Clip IDs are stable integers that persist through save/reload.
  - When a clip is removed, its ID is recycled by Kdenlive.
  - AV clips (video+audio) are auto-split and linked as a group.
  - Deleting one deletes both. Moving one moves both.)";

QString findBinId(const std::shared_ptr<ProjectItemModel>& model, const QString& assetName)
{
    const auto allIds = model->getAllClipIds();
    for (const auto &id : allIds) {
        auto clip = model->getClipByBinID(id);
        if (clip && clip->clipName() == assetName) return id;
    }
    return {};
}

} // namespace clips
} // namespace cli
