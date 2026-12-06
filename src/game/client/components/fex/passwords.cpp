// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "passwords.h"

#include <base/hash.h>
#include <base/io.h>
#include <base/net.h>
#include <base/secure.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/shared/config.h>
#include <engine/storage.h>

#include <game/client/gameclient.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace
{
	const char *const VAULT_FILE = "fex_passwords.vault";
	const char *const KEY_FILE = "fex_passwords.key";
	constexpr int NONCE_SIZE = 12;
	constexpr int TAG_SIZE = SHA256_DIGEST_LENGTH;
	constexpr size_t VAULT_HEADER_SIZE = 8 + NONCE_SIZE + 4;
	constexpr unsigned char VAULT_MAGIC[8] = {'F', 'e', 'X', 'V', 'a', 'u', 'l', 't'};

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

	/** One 64-byte ChaCha20 block. */
	void ChaCha20Block(const unsigned char *pKey, uint32_t Counter, const unsigned char *pNonce, unsigned char *pOut)
	{
		uint32_t State[16] = {
			0x61707865, 0x3320646e, 0x79622d32, 0x6b206574,
		};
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

	void AppendU32(std::vector<unsigned char> &Data, uint32_t Value)
	{
		unsigned char Buf[4];
		StoreU32(Buf, Value);
		Data.insert(Data.end(), Buf, Buf + sizeof(Buf));
	}

	void AppendString(std::vector<unsigned char> &Data, const char *pValue)
	{
		const size_t Length = std::min<size_t>(str_length(pValue), 65535);
		Data.push_back((unsigned char)(Length & 0xff));
		Data.push_back((unsigned char)((Length >> 8) & 0xff));
		Data.insert(Data.end(), pValue, pValue + Length);
	}

	class CVaultReader
	{
	public:
		CVaultReader(const unsigned char *pData, size_t Size) :
			m_pData(pData), m_Size(Size) {}

		bool U32(uint32_t &Value)
		{
			if(m_Offset + 4 > m_Size)
				return false;
			Value = LoadU32(m_pData + m_Offset);
			m_Offset += 4;
			return true;
		}

		bool String(char *pOut, int OutSize)
		{
			if(m_Offset + 2 > m_Size)
				return false;
			const int Length = m_pData[m_Offset] | (m_pData[m_Offset + 1] << 8);
			m_Offset += 2;
			if(Length < 0 || Length >= OutSize || m_Offset + (size_t)Length > m_Size)
				return false;
			memcpy(pOut, m_pData + m_Offset, Length);
			pOut[Length] = '\0';
			m_Offset += Length;
			return true;
		}

		bool AtEnd() const { return m_Offset == m_Size; }

	private:
		const unsigned char *m_pData;
		size_t m_Size;
		size_t m_Offset = 0;
	};

	bool CurrentServer(IClient *pClient, char *pOut, int OutSize)
	{
		const int State = pClient->State();
		if(State != IClient::STATE_ONLINE && State != IClient::STATE_LOADING)
			return false;
		const NETADDR &Address = pClient->ServerAddress();
		if(Address.type == NETTYPE_INVALID)
			return false;
		net_addr_str(&Address, pOut, OutSize, true);
		return pOut[0] != '\0';
	}
} // namespace

CPasswords::CPasswords()
{
}

void CPasswords::LoadKey()
{
	IOHANDLE File = Storage()->OpenFile(KEY_FILE, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(File)
	{
		const unsigned Read = io_read(File, m_aVaultKey, sizeof(m_aVaultKey));
		io_close(File);
		if(Read == sizeof(m_aVaultKey))
		{
			m_VaultKeyLoaded = true;
			return;
		}
	}

	// A per-installation random key, kept beside the vault and never written to
	// the readable settings file. A fresh install gets a fresh key.
	secure_random_fill(m_aVaultKey, sizeof(m_aVaultKey));
	m_VaultKeyLoaded = true;
	IOHANDLE Out = Storage()->OpenFile(KEY_FILE, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(Out)
	{
		io_write(Out, m_aVaultKey, sizeof(m_aVaultKey));
		io_close(Out);
	}
}

void CPasswords::LoadVault()
{
	if(!m_VaultKeyLoaded || m_VaultLoaded)
		return;
	m_VaultLoaded = true;

	IOHANDLE File = Storage()->OpenFile(VAULT_FILE, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(!File)
		return;

	std::vector<unsigned char> Data;
	unsigned char aBuf[4096];
	unsigned Read;
	while((Read = io_read(File, aBuf, sizeof(aBuf))) > 0)
		Data.insert(Data.end(), aBuf, aBuf + Read);
	io_close(File);

	if(Data.size() < VAULT_HEADER_SIZE + TAG_SIZE)
		return;
	if(memcmp(Data.data(), VAULT_MAGIC, sizeof(VAULT_MAGIC)) != 0)
		return;

	const unsigned char *pNonce = Data.data() + sizeof(VAULT_MAGIC);
	const uint32_t Length = LoadU32(Data.data() + sizeof(VAULT_MAGIC) + NONCE_SIZE);
	if(Length > Data.size() - VAULT_HEADER_SIZE - TAG_SIZE)
		return;

	const unsigned char *pCipher = Data.data() + VAULT_HEADER_SIZE;
	const unsigned char *pTag = pCipher + Length;

	std::vector<unsigned char> TagInput;
	TagInput.insert(TagInput.end(), m_aVaultKey, m_aVaultKey + sizeof(m_aVaultKey));
	TagInput.insert(TagInput.end(), pNonce, pNonce + NONCE_SIZE);
	TagInput.insert(TagInput.end(), pCipher, pCipher + Length);
	const SHA256_DIGEST Expected = sha256(TagInput.data(), TagInput.size());
	if(memcmp(Expected.data, pTag, TAG_SIZE) != 0)
		return;

	std::vector<unsigned char> Plain(pCipher, pCipher + Length);
	ChaCha20Xor(m_aVaultKey, pNonce, Plain.data(), Plain.size());

	CVaultReader Reader(Plain.data(), Plain.size());
	uint32_t Count = 0;
	if(!Reader.U32(Count) || Count > MAX_ENTRIES)
		return;

	std::vector<SEntry> Loaded;
	Loaded.reserve(Count);
	for(uint32_t i = 0; i < Count; i++)
	{
		SEntry Entry;
		if(!Reader.String(Entry.m_aLabel, sizeof(Entry.m_aLabel)) ||
			!Reader.String(Entry.m_aName, sizeof(Entry.m_aName)) ||
			!Reader.String(Entry.m_aPassword, sizeof(Entry.m_aPassword)) ||
			!Reader.String(Entry.m_aServer, sizeof(Entry.m_aServer)))
			return;
		Loaded.push_back(Entry);
	}
	if(!Reader.AtEnd())
		return;
	// Entries added from an older plain-text config are already in memory. Merge
	// the vault into them instead of dropping either side.
	for(const SEntry &Entry : Loaded)
	{
		bool Exists = false;
		for(const SEntry &Current : m_vEntries)
		{
			if(Entry.m_aLabel[0] != '\0')
				Exists = str_comp_nocase(Current.m_aLabel, Entry.m_aLabel) == 0;
			else
				Exists = Current.m_aLabel[0] == '\0' && str_comp(Current.m_aServer, Entry.m_aServer) == 0;
			if(Exists)
				break;
		}
		if(!Exists && (int)m_vEntries.size() < MAX_ENTRIES)
			m_vEntries.push_back(Entry);
	}
}

bool CPasswords::SaveVault() const
{
	if(!m_VaultKeyLoaded)
		return false;

	std::vector<unsigned char> Plain;
	AppendU32(Plain, (uint32_t)m_vEntries.size());
	for(const SEntry &Entry : m_vEntries)
	{
		AppendString(Plain, Entry.m_aLabel);
		AppendString(Plain, Entry.m_aName);
		AppendString(Plain, Entry.m_aPassword);
		AppendString(Plain, Entry.m_aServer);
	}

	unsigned char aNonce[NONCE_SIZE];
	secure_random_fill(aNonce, sizeof(aNonce));

	std::vector<unsigned char> Cipher = Plain;
	ChaCha20Xor(m_aVaultKey, aNonce, Cipher.data(), Cipher.size());

	std::vector<unsigned char> TagInput;
	TagInput.insert(TagInput.end(), m_aVaultKey, m_aVaultKey + sizeof(m_aVaultKey));
	TagInput.insert(TagInput.end(), aNonce, aNonce + NONCE_SIZE);
	TagInput.insert(TagInput.end(), Cipher.begin(), Cipher.end());
	const SHA256_DIGEST Tag = sha256(TagInput.data(), TagInput.size());

	IOHANDLE File = Storage()->OpenFile(VAULT_FILE, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
		return false;

	unsigned char aLength[4];
	StoreU32(aLength, (uint32_t)Cipher.size());
	io_write(File, VAULT_MAGIC, sizeof(VAULT_MAGIC));
	io_write(File, aNonce, sizeof(aNonce));
	io_write(File, aLength, sizeof(aLength));
	if(!Cipher.empty())
		io_write(File, Cipher.data(), Cipher.size());
	io_write(File, Tag.data, TAG_SIZE);
	io_close(File);
	return true;
}

int CPasswords::Find(const char *pLabel) const
{
	for(size_t i = 0; i < m_vEntries.size(); i++)
		if(str_comp_nocase(m_vEntries[i].m_aLabel, pLabel) == 0)
			return (int)i;
	return -1;
}

void CPasswords::SuggestPassword(char *pOut, int OutSize)
{
	static const char s_aChars[] = "abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
	const int Count = 18;
	const int Chars = (int)sizeof(s_aChars) - 1;
	int i = 0;
	for(; i < Count && i < OutSize - 1; i++)
		pOut[i] = s_aChars[rand() % Chars];
	pOut[i] = '\0';
}

bool CPasswords::Add(const char *pLabel, const char *pName, const char *pPassword, const char *pServer)
{
	if(pName[0] == '\0' || pPassword[0] == '\0')
		return false;

	char aServer[MAX_SERVER] = "";
	if(pLabel[0] == '\0')
	{
		if(pServer && pServer[0] != '\0')
			str_copy(aServer, pServer);
		else if(!CurrentServer(Client(), aServer, sizeof(aServer)))
			return false;
	}

	if(pLabel[0] != '\0' && Find(pLabel) >= 0)
		return false;
	if(pLabel[0] == '\0')
	{
		for(const SEntry &Existing : m_vEntries)
			if(Existing.m_aLabel[0] == '\0' && str_comp(Existing.m_aServer, aServer) == 0)
				return false;
	}
	if((int)m_vEntries.size() >= MAX_ENTRIES)
		return false;

	SEntry Entry;
	str_copy(Entry.m_aLabel, pLabel);
	str_copy(Entry.m_aName, pName);
	str_copy(Entry.m_aPassword, pPassword);
	str_copy(Entry.m_aServer, aServer);
	m_vEntries.push_back(Entry);
	SaveVault();
	return true;
}

bool CPasswords::Update(int Index, const char *pLabel, const char *pName, const char *pPassword, const char *pServer)
{
	if(Index < 0 || Index >= (int)m_vEntries.size())
		return false;
	if(pName[0] == '\0' || pPassword[0] == '\0')
		return false;

	const SEntry &Old = m_vEntries[Index];
	char aServer[MAX_SERVER] = "";
	if(pLabel[0] == '\0')
	{
		if(pServer && pServer[0] != '\0')
			str_copy(aServer, pServer);
		else if(Old.m_aServer[0] != '\0')
			str_copy(aServer, Old.m_aServer);
		else if(!CurrentServer(Client(), aServer, sizeof(aServer)))
			return false;

		for(size_t i = 0; i < m_vEntries.size(); i++)
			if((int)i != Index && m_vEntries[i].m_aLabel[0] == '\0' && str_comp(m_vEntries[i].m_aServer, aServer) == 0)
				return false;
	}
	else
	{
		for(size_t i = 0; i < m_vEntries.size(); i++)
			if((int)i != Index && str_comp_nocase(m_vEntries[i].m_aLabel, pLabel) == 0)
				return false;
	}

	SEntry &Entry = m_vEntries[Index];
	str_copy(Entry.m_aLabel, pLabel);
	str_copy(Entry.m_aName, pName);
	str_copy(Entry.m_aPassword, pPassword);
	str_copy(Entry.m_aServer, aServer);
	if(m_AutoLoginIndex == Index)
		m_AutoLoginIndex = -1;
	SaveVault();
	return true;
}

void CPasswords::Remove(int Index)
{
	if(Index < 0 || Index >= (int)m_vEntries.size())
		return;
	m_vEntries.erase(m_vEntries.begin() + Index);
	if(m_AutoLoginIndex == Index)
		m_AutoLoginIndex = -1;
	else if(m_AutoLoginIndex > Index)
		m_AutoLoginIndex--;
	SaveVault();
}

bool CPasswords::Send(int Index, int Mode)
{
	if(Index < 0 || Index >= (int)m_vEntries.size())
		return false;
	if(Client()->State() != IClient::STATE_ONLINE || GameClient()->m_Snap.m_LocalClientId < 0)
		return false;
	const SEntry &Entry = m_vEntries[Index];
	char aLine[MAX_NAME + MAX_PASSWORD + 32];
	if(Mode == MODE_REGISTER)
		str_format(aLine, sizeof(aLine), "/register %s %s", Entry.m_aName, Entry.m_aPassword);
	else if(Mode == MODE_LOGIN)
		str_format(aLine, sizeof(aLine), "/login %s %s", Entry.m_aName, Entry.m_aPassword);
	else
		str_format(aLine, sizeof(aLine), "/login %s", Entry.m_aPassword);
	GameClient()->m_Chat.SendChat(0, aLine);
	return true;
}

void CPasswords::OnInit()
{
	LoadKey();
	const bool HadEntries = !m_vEntries.empty();
	LoadVault();
	if(HadEntries)
		SaveVault();
}

void CPasswords::OnUpdate()
{
	if(m_AutoLoginIndex < 0)
		return;
	if(Client()->State() != IClient::STATE_ONLINE)
	{
		m_AutoLoginIndex = -1;
		return;
	}
	if(time_get() < m_AutoLoginAt)
		return;
	if(GameClient()->m_Snap.m_LocalClientId < 0)
	{
		if(time_get() > m_AutoLoginDeadline)
			m_AutoLoginIndex = -1;
		return;
	}

	const int Index = m_AutoLoginIndex;
	m_AutoLoginIndex = -1;
	if(!Send(Index, MODE_LOGIN) && time_get() < m_AutoLoginDeadline)
	{
		// The local client id can appear a moment after the join; retry briefly
		// instead of dropping the automatic login on the first attempt.
		m_AutoLoginIndex = Index;
		m_AutoLoginAt = time_get() + time_freq() / 2;
	}
}

void CPasswords::OnStateChange(int NewState, int OldState)
{
	m_AutoLoginIndex = -1;
	if(NewState != IClient::STATE_ONLINE)
		return;

	char aServer[MAX_SERVER];
	if(!CurrentServer(Client(), aServer, sizeof(aServer)))
		return;

	for(int i = 0; i < (int)m_vEntries.size(); i++)
	{
		const SEntry &Entry = m_vEntries[i];
		if(Entry.m_aLabel[0] != '\0' || str_comp(Entry.m_aServer, aServer) != 0)
			continue;
		m_AutoLoginIndex = i;
		m_AutoLoginAt = time_get() + 2 * time_freq();
		m_AutoLoginDeadline = m_AutoLoginAt + 12 * time_freq();
		break;
	}
}

void CPasswords::ConAdd(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	if(!pThis->Add(pResult->GetString(0), pResult->GetString(1), pResult->GetString(2)))
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "passwords", "could not add entry (empty name/password, duplicate label or server, or full)");
}

void CPasswords::ConRemove(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	const int Index = pThis->Find(pResult->GetString(0));
	if(Index < 0)
	{
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "passwords", "unknown entry");
		return;
	}
	pThis->Remove(Index);
}

void CPasswords::ConList(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	char aBuf[256];
	for(const SEntry &Entry : pThis->m_vEntries)
	{
		// Never print the secret back into the console history.
		if(Entry.m_aLabel[0])
			str_format(aBuf, sizeof(aBuf), "%s  %s  ********", Entry.m_aLabel, Entry.m_aName);
		else
			str_format(aBuf, sizeof(aBuf), "[auto] %s  %s  ********", Entry.m_aServer, Entry.m_aName);
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "passwords", aBuf);
	}
}

void CPasswords::ConGenerate(IConsole::IResult *pResult, void *pUserData)
{
	char aBuf[64];
	SuggestPassword(aBuf, sizeof(aBuf));
	static_cast<CPasswords *>(pUserData)->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "passwords", aBuf);
}

void CPasswords::ConRegister(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	pThis->Send(pThis->Find(pResult->GetString(0)), CPasswords::MODE_REGISTER);
}

void CPasswords::ConLogin(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	pThis->Send(pThis->Find(pResult->GetString(0)), CPasswords::MODE_LOGIN);
}

void CPasswords::ConLoginOnly(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	pThis->Send(pThis->Find(pResult->GetString(0)), CPasswords::MODE_LOGIN_ONLY);
}

void CPasswords::OnConsoleInit()
{
	Console()->Register("password_add", "s[label] s[name] s[password]", CFGFLAG_CLIENT, ConAdd, this, "Store server login credentials (empty label = auto-login on this server)");
	Console()->Register("password_remove", "s[label]", CFGFLAG_CLIENT, ConRemove, this, "Remove stored credentials");
	Console()->Register("password_list", "", CFGFLAG_CLIENT, ConList, this, "List stored credentials (passwords hidden)");
	Console()->Register("password_generate", "", CFGFLAG_CLIENT, ConGenerate, this, "Print a suggested password");
	Console()->Register("password_register", "s[label]", CFGFLAG_CLIENT, ConRegister, this, "Send /register name password");
	Console()->Register("password_login", "s[label]", CFGFLAG_CLIENT, ConLogin, this, "Send /login name password");
	Console()->Register("password_login_only", "s[label]", CFGFLAG_CLIENT, ConLoginOnly, this, "Send /login password");
}
