#pragma once
// Persistent format and OTA identifiers from Studio 2.6. They are data keys,
// not display names. Changing them disconnects installed devices from their
// existing settings, archives or WLAN update path.
namespace compat {
constexpr char wifiStore[] = "fm1net";
constexpr char patchStore[] = "fm1live";
constexpr char archiveDir[] = "/littlefs/fm1studio";
}
namespace install {
constexpr char product[] = "FM1-S3:STUDIO:APP:v1";
}
