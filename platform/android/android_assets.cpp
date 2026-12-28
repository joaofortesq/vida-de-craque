#ifdef __ANDROID__
#include "android_assets.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_system.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include <cstring>

#include "asset_list.hpp"

static void ExtractAsset(const char* assetFile, const std::string& destFile) {
  // If destination file already exists, check if it's 0 bytes
  struct stat st;
  if (stat(destFile.c_str(), &st) == 0 && st.st_size == 0) {
    remove(destFile.c_str());
  }

  SDL_RWops* src = SDL_RWFromFile(assetFile, "rb");
  if (!src) return;

  SDL_RWops* dst = SDL_RWFromFile(destFile.c_str(), "wb");
  if (!dst) {
    SDL_RWclose(src);
    return;
  }

  char buffer[8192];
  size_t read_bytes;
  size_t total_written = 0;
  while ((read_bytes = SDL_RWread(src, buffer, 1, sizeof(buffer))) > 0) {
    SDL_RWwrite(dst, buffer, 1, read_bytes);
    total_written += read_bytes;
  }
  SDL_RWclose(dst);
  SDL_RWclose(src);

  // If extraction wrote 0 bytes, remove the file so an empty file is never left on disk
  if (total_written == 0) {
    remove(destFile.c_str());
  }
}

void InitAndroidAssets() {
  std::string internalPath = SDL_AndroidGetInternalStoragePath();

  // O marcador guarda a versao dos arquivos ja copiados. Mudou o APK, copia de novo.
  std::string marker = internalPath + "/versao.txt";
  std::string current;
  if (SDL_RWops *f = SDL_RWFromFile(marker.c_str(), "rb")) {
    char buffer[64] = {0};
    SDL_RWread(f, buffer, 1, sizeof(buffer) - 1);
    SDL_RWclose(f);
    current = buffer;
  }

  if (current != asset_version) {
    for (int i = 0; asset_dirs[i] != nullptr; i++) {
      mkdir((internalPath + "/" + asset_dirs[i]).c_str(), 0777);
    }
    for (int i = 0; asset_files[i] != nullptr; i++) {
      std::string target = internalPath + "/" + asset_files[i];
      remove(target.c_str());
      ExtractAsset(asset_files[i], target);
    }
    if (SDL_RWops *f = SDL_RWFromFile(marker.c_str(), "wb")) {
      SDL_RWwrite(f, asset_version, 1, strlen(asset_version));
      SDL_RWclose(f);
    }
  }

  chdir(internalPath.c_str());
}
#endif
