// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "encrypted_file.h"

#include <base/hash.h>
#include <base/io.h>
#include <base/secure.h>

#include <engine/storage.h>

#include <algorithm>
#include <cstring>

namespace
{
	constexpr int NONCE_SIZE = 12;
	constexpr int TAG_SIZE = SHA256_DIGEST_LENGTH;
	constexpr size_t HEADER_SIZE = 8 + NONCE_SIZE + 4;
	constexpr unsigned char MAGIC[8] = {'F', 'e', 'X', 'S', 'a', 'v', 'e', '1'};
	constexpr size_t MAX_FILE_SIZE = 64 * 1024;

	uint32_t LoadU32(const unsigned char *pData)
	{
		return (uint32_t)pData[0] | ((uint32_t)pData[1] << 8) | ((uint32_t)pData[2] << 16) | ((uint32_t)pData[3] << 24);
	}

	void StoreU32(unsigned char *pData, uint32_t Value)
	{
		pData[0] = (unsigned char)(Value & 0xff);
		pData[1] = (unsigned char)((Value >> 8) & 0xff);
		pData[2] = (unsigned char)((Value >> 16) & 0xff);
		pData[3] = (unsigned char)((Value >> 24) & 0xff);
	}

	uint32_t Rotl32(uint32_t Value, int Bits)
	{
		return (Value << Bits) | (Value >> (32 - Bits));
	}

	void QuarterRound(uint32_t &A, uint32_t &B, uint32_t &C, uint32_t &D)
	{
		A += B;
		D ^= A;
		D = Rotl32(D, 16);
		C += D;
		B ^= C;
		B = Rotl32(B, 12);
		A += B;
		D ^= A;
		D = Rotl32(D, 8);
		C += D;
		B ^= C;
		B = Rotl32(B, 7);
	}

	void ChaCha20Block(const unsigned char *pKey, uint32_t Counter, const unsigned char *pNonce, unsigned char *pOut)
	{
		uint32_t State[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
		for(int i = 0; i < 8; i++)
			State[4 + i] = LoadU32(pKey + i * 4);
		State[12] = Counter;
		for(int i = 0; i < 3; i++)
			State[13 + i] = LoadU32(pNonce + i * 4);

		uint32_t Work[16];
		memcpy(Work, State, sizeof(Work));
		for(int Round = 0; Round < 10; Round++)
		{
			QuarterRound(Work[0], Work[4], Work[8], Work[12]);
			QuarterRound(Work[1], Work[5], Work[9], Work[13]);
			QuarterRound(Work[2], Work[6], Work[10], Work[14]);
			QuarterRound(Work[3], Work[7], Work[11], Work[15]);
			QuarterRound(Work[0], Work[5], Work[10], Work[15]);
			QuarterRound(Work[1], Work[6], Work[11], Work[12]);
			QuarterRound(Work[2], Work[7], Work[8], Work[13]);
			QuarterRound(Work[3], Work[4], Work[9], Work[14]);
		}
		for(int i = 0; i < 16; i++)
			StoreU32(pOut + i * 4, Work[i] + State[i]);
	}

	void ChaCha20Xor(const unsigned char *pKey, const unsigned char *pNonce, unsigned char *pData, size_t Size)
	{
		unsigned char Block[64];
		uint32_t Counter = 0;
		for(size_t Offset = 0; Offset < Size; Offset += sizeof(Block))
		{
			ChaCha20Block(pKey, Counter++, pNonce, Block);
			const size_t Chunk = std::min(sizeof(Block), Size - Offset);
			for(size_t i = 0; i < Chunk; i++)
				pData[Offset + i] ^= Block[i];
		}
	}

	bool LoadKey(IStorage *pStorage, const char *pKeyFile, unsigned char *pKey)
	{
		IOHANDLE File = pStorage->OpenFile(pKeyFile, IOFLAG_READ, IStorage::TYPE_SAVE);
		if(File)
		{
			const unsigned Read = io_read(File, pKey, 32);
			io_close(File);
			if(Read == 32)
				return true;
		}

		secure_random_fill(pKey, 32);
		IOHANDLE Out = pStorage->OpenFile(pKeyFile, IOFLAG_WRITE, IStorage::TYPE_SAVE);
		if(!Out)
			return false;
		const bool Written = io_write(Out, pKey, 32) == 32;
		io_close(Out);
		return Written;
	}
} // namespace

bool FeXVault::Load(IStorage *pStorage, const char *pFile, const char *pKeyFile, std::vector<unsigned char> &Data)
{
	Data.clear();
	if(pStorage == nullptr)
		return false;

	unsigned char aKey[32];
	if(!LoadKey(pStorage, pKeyFile, aKey))
		return false;

	IOHANDLE File = pStorage->OpenFile(pFile, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(!File)
		return false;

	std::vector<unsigned char> Raw;
	unsigned char aBuffer[4096];
	unsigned Read;
	while((Read = io_read(File, aBuffer, sizeof(aBuffer))) > 0)
	{
		if(Raw.size() + Read > MAX_FILE_SIZE)
		{
			io_close(File);
			return false;
		}
		Raw.insert(Raw.end(), aBuffer, aBuffer + Read);
	}
	io_close(File);

	if(Raw.size() < HEADER_SIZE + TAG_SIZE || memcmp(Raw.data(), MAGIC, sizeof(MAGIC)) != 0)
		return false;

	const unsigned char *pNonce = Raw.data() + sizeof(MAGIC);
	const uint32_t Length = LoadU32(Raw.data() + sizeof(MAGIC) + NONCE_SIZE);
	if(Length > Raw.size() - HEADER_SIZE - TAG_SIZE)
		return false;

	const unsigned char *pCipher = Raw.data() + HEADER_SIZE;
	const unsigned char *pTag = pCipher + Length;

	std::vector<unsigned char> TagInput;
	TagInput.insert(TagInput.end(), aKey, aKey + sizeof(aKey));
	TagInput.insert(TagInput.end(), pNonce, pNonce + NONCE_SIZE);
	TagInput.insert(TagInput.end(), pCipher, pCipher + Length);
	const SHA256_DIGEST Expected = sha256(TagInput.data(), TagInput.size());
	if(memcmp(Expected.data, pTag, TAG_SIZE) != 0)
		return false;

	Data.assign(pCipher, pCipher + Length);
	ChaCha20Xor(aKey, pNonce, Data.data(), Data.size());
	return true;
}

bool FeXVault::Save(IStorage *pStorage, const char *pFile, const char *pKeyFile, const unsigned char *pData, size_t DataSize)
{
	if(pStorage == nullptr || DataSize > MAX_FILE_SIZE)
		return false;

	unsigned char aKey[32];
	if(!LoadKey(pStorage, pKeyFile, aKey))
		return false;

	unsigned char aNonce[NONCE_SIZE];
	secure_random_fill(aNonce, sizeof(aNonce));

	std::vector<unsigned char> Cipher(pData, pData + DataSize);
	ChaCha20Xor(aKey, aNonce, Cipher.data(), Cipher.size());

	std::vector<unsigned char> TagInput;
	TagInput.insert(TagInput.end(), aKey, aKey + sizeof(aKey));
	TagInput.insert(TagInput.end(), aNonce, aNonce + sizeof(aNonce));
	TagInput.insert(TagInput.end(), Cipher.begin(), Cipher.end());
	const SHA256_DIGEST Tag = sha256(TagInput.data(), TagInput.size());

	IOHANDLE File = pStorage->OpenFile(pFile, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
		return false;

	unsigned char aLength[4];
	StoreU32(aLength, (uint32_t)Cipher.size());
	io_write(File, MAGIC, sizeof(MAGIC));
	io_write(File, aNonce, sizeof(aNonce));
	io_write(File, aLength, sizeof(aLength));
	if(!Cipher.empty())
		io_write(File, Cipher.data(), Cipher.size());
	io_write(File, Tag.data, TAG_SIZE);
	io_close(File);
	return true;
}
