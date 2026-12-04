#include <cetus/ui.h>
#include <cassert>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define CETUS_FONT_DIR "C:/Windows/Fonts"
#define FONT_TTF CETUS_FONT_DIR "/arial.ttf"
#define FONT_TTC CETUS_FONT_DIR "/msgothic.ttc"
#else
#define CETUS_FONT_DIR "/usr/share/fonts/truetype/dejavu"
#define FONT_TTF CETUS_FONT_DIR "/DejaVuSans.ttf"
#define FONT_TTC FONT_TTF
#endif

static const char* findOtf() {
#ifdef _WIN32
    return nullptr;
#else
    return "/usr/share/fonts/opentype/urw-base35/NimbusSans-Regular.otf";
#endif
}

int main() {
    assert(ct_font_supports(FONT_TTF) == 1);
    assert(ct_font_supports(FONT_TTC) == 1);
    assert(ct_font_supports("nonexistent.ttf") == 0);

    const char* otf = findOtf();
    if (otf) assert(ct_font_supports(otf) == 1);

    std::printf("Cetus font format test passed (TTF, TTC%s)\n", otf ? ", OTF" : "");
    return 0;
}
