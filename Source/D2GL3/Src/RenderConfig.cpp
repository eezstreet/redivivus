#include "Source/D2GL3/Src/RenderConfig.h"

namespace D2GL3 {

Settings& GetSettings() {
    static Settings sSettings = { "", "", "", 100, 0, 1, 100 };
    return sSettings;
}

}  // namespace D2GL3
