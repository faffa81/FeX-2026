// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_ENCRYPTED_FILE_H
#define GAME_CLIENT_COMPONENTS_FEX_ENCRYPTED_FILE_H

#include <cstddef>
#include <vector>

class IStorage;

/**
 * Small authenticated-encryption file used by FeX's local profile data.
 *
 * The key is generated once per installation and kept next to the encrypted
 * file, the same model as the saved-passwords vault. The data itself is
 * ChaCha20-encrypted and authenticated with SHA-256, so editing the file can
 * be detected instead of silently producing nonsense values.
 */
namespace FeXVault
{
	bool Load(IStorage *pStorage, const char *pFile, const char *pKeyFile, std::vector<unsigned char> &Data);
	bool Save(IStorage *pStorage, const char *pFile, const char *pKeyFile, const unsigned char *pData, size_t DataSize);
} // namespace FeXVault

#endif
