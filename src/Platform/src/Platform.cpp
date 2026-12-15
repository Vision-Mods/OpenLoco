#include "Platform.h"

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_misc.h>
#include <thread>

namespace OpenLoco::Platform
{
    bool openFolder(const fs::path& path)
    {
        std::error_code ec;
        fs::create_directories(path, ec);

        // A percent-encoded file URL
        std::string url = "file://";
        const auto generic = path.generic_u8string();
        if (generic.empty() || generic.front() != u8'/')
        {
            url += '/'; // file:///C:/…
        }
        static constexpr char kHex[] = "0123456789ABCDEF";
        for (const auto c8 : generic)
        {
            const auto c = static_cast<unsigned char>(c8);
            const bool unreserved = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
                || c == '-' || c == '.' || c == '_' || c == '~' || c == '/' || c == ':';
            if (unreserved)
            {
                url += static_cast<char>(c);
            }
            else
            {
                url += '%';
                url += kHex[c >> 4];
                url += kHex[c & 0xF];
            }
        }
        return SDL_OpenURL(url.c_str());
    }

    fs::path showFolderPicker(const std::string& title)
    {
        using namespace std::literals;
        enum
        {
            failed,
            cancelled,
            inprogress,
            ok
        };
        struct userdata_t
        {
            fs::path dir;
            int status = inprogress;
        } data;

        auto callback = [](void* userdata, const char* const* filelist, int) {
            auto d = static_cast<userdata_t*>(userdata);

            if (!filelist)
            {
                d->status = failed;
                return;
            }
            if (!filelist[0])
            {
                d->status = cancelled;
                return;
            }

            d->dir = filelist[0];
            d->status = ok;
        };

        auto props = SDL_CreateProperties();
        SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_TITLE_STRING, title.c_str());
        SDL_SetBooleanProperty(props, SDL_PROP_FILE_DIALOG_MANY_BOOLEAN, false);

        SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFOLDER, callback, &data, props);

        // SDL's File dialogs are async, wait for it to close
        do
        {
            std::this_thread::sleep_for(100ms);
            SDL_PumpEvents();
        } while (data.status == inprogress);

        if (data.status != ok)
        {
            auto emsg = "unknown error :(";

            if (data.status == failed)
            {
                emsg = SDL_GetError();
            }
            else if (data.status == cancelled)
            {
                emsg = "User didn't pick a folder";
            }

            fprintf(stderr, "Platform::%s failed: %s\n", __func__, emsg);
        }

        SDL_DestroyProperties(props);

        return data.dir;
    }
}
