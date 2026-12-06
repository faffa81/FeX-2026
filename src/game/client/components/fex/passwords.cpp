// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "passwords.h"

#include <base/str.h>

#include <engine/shared/config.h>

#include <game/client/gameclient.h>

CPasswords::CPasswords()
{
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

bool CPasswords::Add(const char *pLabel, const char *pName, const char *pPassword)
{
	if(pLabel[0] == '\0' || pName[0] == '\0' || pPassword[0] == '\0')
		return false;
	if(Find(pLabel) >= 0 || (int)m_vEntries.size() >= MAX_ENTRIES)
		return false;
	SEntry Entry;
	str_copy(Entry.m_aLabel, pLabel);
	str_copy(Entry.m_aName, pName);
	str_copy(Entry.m_aPassword, pPassword);
	m_vEntries.push_back(Entry);
	return true;
}

bool CPasswords::Update(int Index, const char *pLabel, const char *pName, const char *pPassword)
{
	if(Index < 0 || Index >= (int)m_vEntries.size())
		return false;
	if(pLabel[0] == '\0' || pName[0] == '\0' || pPassword[0] == '\0')
		return false;
	for(size_t i = 0; i < m_vEntries.size(); i++)
		if((int)i != Index && str_comp_nocase(m_vEntries[i].m_aLabel, pLabel) == 0)
			return false;
	SEntry &Entry = m_vEntries[Index];
	str_copy(Entry.m_aLabel, pLabel);
	str_copy(Entry.m_aName, pName);
	str_copy(Entry.m_aPassword, pPassword);
	return true;
}

void CPasswords::Remove(int Index)
{
	if(Index < 0 || Index >= (int)m_vEntries.size())
		return;
	m_vEntries.erase(m_vEntries.begin() + Index);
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

void CPasswords::ConAdd(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	if(!pThis->Add(pResult->GetString(0), pResult->GetString(1), pResult->GetString(2)))
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "passwords", "could not add entry (empty, duplicate or full)");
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
		str_format(aBuf, sizeof(aBuf), "%s  %s  %s", Entry.m_aLabel, Entry.m_aName, Entry.m_aPassword);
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
	IConfigManager *pConfigManager = Kernel()->RequestInterface<IConfigManager>();
	if(pConfigManager)
		pConfigManager->RegisterCallback(ConfigSaveCallback, this, ConfigDomain::TCLIENT);

	Console()->Register("password_add", "s[label] s[name] s[password]", CFGFLAG_CLIENT, ConAdd, this, "Store server login credentials");
	Console()->Register("password_remove", "s[label]", CFGFLAG_CLIENT, ConRemove, this, "Remove stored credentials");
	Console()->Register("password_list", "", CFGFLAG_CLIENT, ConList, this, "List stored credentials");
	Console()->Register("password_generate", "", CFGFLAG_CLIENT, ConGenerate, this, "Print a suggested password");
	Console()->Register("password_register", "s[label]", CFGFLAG_CLIENT, ConRegister, this, "Send /register name password");
	Console()->Register("password_login", "s[label]", CFGFLAG_CLIENT, ConLogin, this, "Send /login name password");
	Console()->Register("password_login_only", "s[label]", CFGFLAG_CLIENT, ConLoginOnly, this, "Send /login password");
}

void CPasswords::ConfigSaveCallback(IConfigManager *pConfigManager, void *pUserData)
{
	auto *pThis = static_cast<CPasswords *>(pUserData);
	char aBuf[(MAX_LABEL + MAX_NAME + MAX_PASSWORD) * 2 + 64];
	for(const SEntry &Entry : pThis->m_vEntries)
	{
		str_format(aBuf, sizeof(aBuf), "password_add \"%s\" \"%s\" \"%s\"", Entry.m_aLabel, Entry.m_aName, Entry.m_aPassword);
		pConfigManager->WriteLine(aBuf, ConfigDomain::TCLIENT);
	}
}
